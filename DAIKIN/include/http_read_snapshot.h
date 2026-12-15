/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include <Arduino.h>
#include <atomic>
#include <utility>
#include <freertos/semphr.h>

// One application writer, HTTP task readers. No I/O or JSON work under the
// mutex. The application writer never waits; HTTP may wait at most one RTOS
// tick for a short publication swap, then reports busy on sustained contention.
// The lease prevents a stalled application from serving indefinitely valid
// sensor flags. Strings are never borrowed outside a locked copy.
class HttpReadSnapshot {
  SemaphoreHandle_t mutex_=nullptr;
  std::atomic<bool> valid_{false};
  std::atomic<uint32_t> checkedAt_{0};
  uint32_t validUntil_=0;
  bool hasDeadline_=false;
  std::atomic<uint32_t> unavailable_{0},expired_{0},contended_{0},allocationFailed_{0};
  String data_;
  bool leaseExpired(uint32_t now)const{
    return int32_t(now-checkedAt_.load(std::memory_order_acquire))>2000;
  }
  bool sampleExpired(uint32_t now)const{
    return hasDeadline_&&int32_t(now-validUntil_)>=0;
  }
#ifndef IOTCLOUD_HUB
  SemaphoreHandle_t scratch_=nullptr;
#endif
public:
  // Called once during setup, before the HTTP task starts.
  bool begin(){
    mutex_=xSemaphoreCreateMutex();
#ifndef IOTCLOUD_HUB
    scratch_=xSemaphoreCreateMutex();
    if(!scratch_)return false;
#endif
    return mutex_!=nullptr;
  }
#ifndef IOTCLOUD_HUB
  // Only the builder and reply assembly compete for transient heap. Never
  // hold this slot across network I/O or while waiting for the main loop.
  class ScratchSlot {
    SemaphoreHandle_t held_;
  public:
    ScratchSlot(HttpReadSnapshot &cache,unsigned ticks):held_(cache.scratch_){
      if(held_&&xSemaphoreTake(held_,ticks)!=pdTRUE)held_=nullptr;
    }
    ~ScratchSlot(){if(held_)xSemaphoreGive(held_);}
    ScratchSlot(const ScratchSlot&)=delete;
    explicit operator bool()const{return held_!=nullptr;}
  };
#endif
  void invalidate(){valid_.store(false,std::memory_order_release);}
  void refresh(uint32_t now){checkedAt_.store(now,std::memory_order_release);}
  bool publish(String &&data,uint32_t now,uint32_t freshFor=0){
    // A normal refresh prepares its replacement before acquiring this lock.
    // Contention must leave the previous complete publication readable.
    String previousData;
    if(!mutex_||xSemaphoreTake(mutex_,0)!=pdTRUE)return false;
    // Arduino String move assignment can copy and free a reusable buffer.
    // Retire the old string first so all heap releases happen after unlock.
    if(data_.length())previousData=std::move(data_);
    data_=std::move(data);hasDeadline_=freshFor!=0;validUntil_=now+freshFor;refresh(now);
    valid_.store(true,std::memory_order_release);xSemaphoreGive(mutex_);return true;
  }
#ifdef IOTCLOUD_BRY88_SCREEN
  // Owner holds the scratch slot. Only take a buffer HTTP cannot serve any
  // more, and keep the actual encoding outside the publication lock.
  void reclaimExpired(String &wire,uint32_t now){
    if(!mutex_||xSemaphoreTake(mutex_,0)!=pdTRUE)return;
    if(!valid_.load(std::memory_order_acquire)||leaseExpired(now)||sampleExpired(now)){
      invalidate();
      if(data_.length())wire=std::move(data_);
    }
    xSemaphoreGive(mutex_);
  }
#endif
  bool copyHttp(String &out){
    // MessagePack map16 {code: ok, data: ...}, including the zero count byte.
    static const char prefix[]={char(0xde),0,2,char(0xa4),'c','o','d','e',char(0xa2),'o','k',char(0xa4),'d','a','t','a',0};
    return copyReply(out,prefix,sizeof(prefix)-1);
  }
  bool copyReply(String &out,const char *prefix,size_t prefixLength){
#ifndef IOTCLOUD_HUB
    ScratchSlot slot(*this,pdMS_TO_TICKS(120));
    if(!slot){++contended_;return false;}
#endif
#ifdef IOTCLOUD_BRY88_SCREEN
    // Only retry a failed allocation. The snapshot mutex is released before
    // waiting and each attempt checks freshness again. No command is replayed.
    for(unsigned attempt=0;attempt<4;++attempt){
      const auto failures=allocationFailed_.load();
      if(copy(out,millis(),prefix,prefixLength))return true;
      if(failures==allocationFailed_.load())return false;
      delay(20);
    }
#endif
    return copy(out,millis(),prefix,prefixLength);
  }
  bool copy(String &out,uint32_t now,const char *prefix=nullptr,size_t prefixLength=0){
    // The caller captures now before entry. The writer may refresh after that
    // capture, so a negative signed age means a newer publication, not expiry.
    // Use the same wrap-safe half-range clock ordering as the owner deadlines.
    if(!valid_.load(std::memory_order_acquire)){++unavailable_;return false;}
    if(leaseExpired(now)){++expired_;return false;}
    if(!mutex_||xSemaphoreTake(mutex_,1)!=pdTRUE){++contended_;return false;}
    // Refreshing the owner lease cannot extend any sample's validity.
    if(sampleExpired(now)){++expired_;xSemaphoreGive(mutex_);return false;}
    bool ok=valid_.load(std::memory_order_acquire)&&data_.length()&&out.reserve(prefixLength+data_.length());
    if(ok){
      out="";
      if(prefixLength)ok=out.concat(prefix,prefixLength);
      if(ok)ok=out.concat(data_.c_str(),data_.length());
    }
    ok=ok&&valid_.load(std::memory_order_acquire);
    if(!ok){if(!valid_.load(std::memory_order_acquire))++unavailable_;else ++allocationFailed_;}
    xSemaphoreGive(mutex_);return ok;
  }
  uint32_t unavailable()const{return unavailable_.load();}
  uint32_t expired()const{return expired_.load();}
  uint32_t contended()const{return contended_.load();}
  uint32_t allocationFailed()const{return allocationFailed_.load();}
  // Application-owner access only. HTTP always uses copy().
  const String &data()const{return data_;}
};
