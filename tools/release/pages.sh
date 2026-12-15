#!/usr/bin/env bash
# Prepare archive -> verify/compile notes -> generate site -> final consistency.
# No argument publishes because the tag workflow invokes this script bare.
set -euo pipefail
mode=publish
case "${1:-}" in
 --preview) mode=preview ;;
 --build-only) mode=build ;;
 "") ;;
 *) echo "usage: $0 [--preview|--build-only]" >&2; exit 2 ;;
esac
python3 -m pip install --quiet Markdown==3.7 cryptography==46.0.3
: "${PHICOMM_PAGES_REPO:=phicomm-io/phicomm-io.github.io}"
: "${PHICOMM_PAGES_BRANCH:=main}"
target=$(mktemp -d)
trap 'rm -rf "$target"' EXIT
if [[ -n "${GH_TOKEN:-}" ]]; then gh auth setup-git; fi
# A fixed snapshot supports offline local builds. Publication always uses actual
# retained files and cryptographically verifies every firmware identity.
if [[ "$mode" == build && -z "${PHICOMM_PAGES_ARCHIVE:-}" ]]; then
 python3 site/build.py build/pages
 echo "Built build/pages from the fixed historical metadata snapshot."
 exit 0
fi
if [[ "$mode" == build ]]; then
 cp -a "$PHICOMM_PAGES_ARCHIVE/." "$target/archive"
else
 gh repo clone "$PHICOMM_PAGES_REPO" "$target/public" -- --depth=1
 mkdir -p "$target/archive"
 for entry in releases ota; do
  if [[ -d "$target/public/$entry" ]]; then cp -a "$target/public/$entry" "$target/archive/"; fi
 done
 # Refresh only this temporary archive. A failed refresh cannot leave partially
 # updated metadata or mutate retained originals used by the final build.
 cp -a "$target/archive" "$target/refresh"
 if python3 tools/release/archive_pages.py "$target/refresh"; then
  cp -a "$target/refresh/." "$target/archive/"
 elif [[ ! -s "$target/archive/releases/index.json" ]]; then
  echo "No verified static archive is available." >&2; exit 1
 else
  echo "Keeping retained archive; upstream refresh failed." >&2
 fi
fi
if [[ "$mode" != build && "${PHICOMM_PAGES_INCLUDE_CANDIDATES:-}" == 1 ]]; then
 # Candidate tags publish immutable R2 assets separately. Fetch and verify them
 # explicitly when updating the public Beta display after a candidate release.
 python3 tools/release/archive_pages.py "$target/archive" --include-candidates --candidates-r2
fi
python3 tools/release/archive_pages.py "$target/archive" --existing
python3 tools/release/native_pages.py "$target/archive"
if [[ "$mode" != build ]]; then
 export PHICOMM_PAGES_RELEASE_DATES="$target/release-dates.tsv"
 gh api --paginate 'repos/phicomm-io/iotcloud-community-firmware/releases?per_page=100' \
  --jq '.[] | select(.published_at and (.draft | not)) | [.tag_name, .published_at] | @tsv' > "$PHICOMM_PAGES_RELEASE_DATES"
fi
if [[ "$mode" != build && "${PHICOMM_PAGES_INCLUDE_CANDIDATES:-}" == 1 ]]; then
 # Mi Home files are uploaded separately after the initial Beta publication.
 gh api --paginate 'repos/phicomm-io/iotcloud-community-firmware/releases?per_page=100' --jq '
   .[] | select(.prerelease and (.draft | not)) |
   select(any(.assets[]; .name == "SHA256SUMS-mi-home-bin")) |
   {tag: .tag_name, assets: [.assets[] | select(.name | test("^daikin_BRY88(AA151K|AB151K|BBA15G)-mi-home[.](all|raw|signed)[.]bin$")) |
     select((.digest // "") | test("^sha256:[a-f0-9]{64}$")) |
     {key: .name, value: {size: .size, sha256: (.digest | ltrimstr("sha256:"))}}] | from_entries} |
   select(.assets | length == 9) | @json' > "$target/mi-home.jsonl"
 if [[ -s "$target/mi-home.jsonl" ]]; then
  head -n 1 "$target/mi-home.jsonl" > site/mi-home-downloads.json
 fi
fi
python3 tests/test_site_docs.py
python3 site/build.py build/pages --archive "$target/archive" --formal
if [[ "$mode" == build ]]; then
 echo "Built and verified build/pages against actual archived firmware."
 exit 0
fi
for entry in .github alpha; do
 if [[ -d "$target/public/$entry" ]]; then cp -a "$target/public/$entry" build/pages/; fi
done
if [[ -d "$target/public/tools" ]]; then
 python3 - "$target/public/tools" <<'PY'
import shutil,sys
shutil.copytree(sys.argv[1], 'build/pages/tools', dirs_exist_ok=True,
                ignore=shutil.ignore_patterns('screen-wallpaper'))
PY
fi
if [[ -f "$target/public/demos/platform/release.json" ]]; then
 rm -rf build/pages/demos/platform
 cp -a "$target/public/demos/platform" build/pages/demos/
fi
python3 site/demo_navigation.py build/pages
if [[ -d build/pages/tools ]]; then
 cp site/demo_navigation.py build/pages/tools/demo_navigation.py
fi
python3 tools/release/user_notes.py --verify-output build/pages --formal
# The live cloud console is pinned by Pages independently of firmware demos.
cmp "$target/public/tools/iotcloud.lock.json" build/pages/tools/iotcloud.lock.json
# The tag workflow supplies the existing OTA credential. Preview and local
# builds never mutate mirrors; public data is uploaded before its pointer.
if [[ "$mode" == publish && -n "${CLOUDFLARE_API_TOKEN:-}" ]]; then
 python3 tools/release/publish_user_notes.py build/pages
fi
# Only generated public files cross the repository boundary. Immutable resources
# are included before their index in the same atomic Git commit.
find "$target/public" -mindepth 1 -maxdepth 1 ! -name .git -exec rm -rf -- {} +
cp -a build/pages/. "$target/public/"
branch="$PHICOMM_PAGES_BRANCH"
if [[ "$mode" == preview ]]; then branch=preview; fi
git -C "$target/public" checkout -B "$branch"
git -C "$target/public" add .
if ! git -C "$target/public" diff --cached --quiet; then
 git -C "$target/public" -c user.name='Phicomm release' -c user.email='release@users.noreply.github.com' \
  commit -m "Publish site from ${GITHUB_SHA:-$(git rev-parse HEAD)}"
 git -C "$target/public" push --force-with-lease origin "HEAD:${branch}"
 echo "Pushed ${branch} to ${PHICOMM_PAGES_REPO}."
else
 echo "No site changes to publish."
fi
