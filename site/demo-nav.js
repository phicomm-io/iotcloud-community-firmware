'use strict';
(() => {
 const home = document.querySelector('[data-demo-home]');
 if (!home) return;
 const label = home.querySelector('[data-demo-home-label]');
 const platform = location.pathname.includes('/demos/platform/');
 const normal = document.createElement('a');
 normal.className = 'demo-site-home';
 normal.href = platform ? '../../iotcloud/' : '../../local/';
 const links = document.createElement('div');
 links.className = 'demo-links';
 home.replaceWith(links);
 links.append(home, normal);
 const screen = document.createElement('a');
 if (location.pathname.includes('/demos/daikin-g3/')) {
  screen.className = 'demo-site-home';
  links.append(screen);
 }
 function update() {
  const english = document.documentElement.lang.startsWith('en');
  if (screen.parentElement) {
   const screenLabel = english ? 'Screen demo' : '屏幕演示';
   if (screen.textContent !== screenLabel) screen.textContent = screenLabel;
   screen.href = '../../dakin_lvgl/' + (english ? '?lang=en' : '');
  }
  const normalText = platform ? (english ? 'Open platform' : '进入正式平台') : (english ? 'Local control' : '本地管理');
  if (normal.textContent !== normalText) normal.textContent = normalText;
  const text = english ? 'Back to website home' : '返回网站首页';
  if (label.textContent !== text) label.textContent = text;
  home.setAttribute('href', english ? '../../en/' : '../../');
  // Vue can replace the platform header when navigating between app routes.
  const target = document.querySelector('.console-nav, .topbar .prefs, .auth-topbar');
  if (target && links.parentElement !== target) target.prepend(links);
  else if (!links.isConnected) document.body.prepend(links);
 }
 new MutationObserver(update).observe(document.documentElement, {
  subtree: true, childList: true, attributes: true, attributeFilter: ['lang']
 });
 update();
})();
