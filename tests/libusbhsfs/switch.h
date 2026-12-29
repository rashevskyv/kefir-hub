// just enough libnx for the FatFs part of libusbhsfs on a PC (tests/test_libusbhsfs.sh)
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <sched.h>
#include <pthread.h>
#include <sys/types.h>
#include <sys/syscall.h>
#include <unistd.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
typedef int8_t s8; typedef int16_t s16; typedef int32_t s32; typedef int64_t s64;
typedef u32 Result; typedef u32 Handle;
#define BIT(n) (1U<<(n))
#define NX_INLINE static inline
#define NX_PACKED __attribute__((packed))
#define NX_IGNORE_ARG(x) (void)(x)
#define R_SUCCEEDED(r) ((r)==0)
#define R_FAILED(r) ((r)!=0)
#define FS_MAX_PATH 0x301
typedef u32 Mutex; // 0 = free, else the owner, as in libnx
NX_INLINE u32 me(void) { return syscall(SYS_gettid); } // the same in every source file
NX_INLINE bool mutexTryLock(Mutex *m) { u32 z = 0; return __atomic_compare_exchange_n(m, &z, me(), false, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED); }
NX_INLINE void mutexLock(Mutex *m) { while (!mutexTryLock(m)) usleep(20); }
NX_INLINE void mutexUnlock(Mutex *m) { __atomic_store_n(m, 0, __ATOMIC_RELEASE); }
NX_INLINE void mutexInit(Mutex *m) { *m = 0; }
NX_INLINE bool mutexIsLockedByCurrentThread(const Mutex *m) { return __atomic_load_n(m, __ATOMIC_RELAXED) == me(); }
NX_INLINE void svcSleepThread(s64 ns) { usleep(ns / 1000); }
typedef struct { int x; } UEvent; typedef struct { int x; } Service;
typedef struct { int x; } UsbHsInterface; typedef struct { int ID; } UsbHsClientIfSession; typedef struct { Service s; } UsbHsClientEpSession;
NX_INLINE bool usbHsIfIsActive(void *p) { (void)p; return true; }
NX_INLINE bool serviceIsActive(void *p) { (void)p; return true; }
ssize_t decode_utf8(u32 *out, const u8 *in);
enum { TimeType_LocalSystemClock };
NX_INLINE Result timeGetCurrentTime(int t, u64 *o) { (void)t; *o = 0; return 1; }
struct usb_endpoint_descriptor { u8 bLength; };
typedef struct { u16 year; u8 month, day, hour, minute, second; } TimeCalendarTime; typedef struct { int x; } TimeCalendarAdditionalInfo;
NX_INLINE Result timeToCalendarTimeWithMyRule(u64 t, TimeCalendarTime *c, TimeCalendarAdditionalInfo *i) { (void)t; (void)c; (void)i; return 1; }
