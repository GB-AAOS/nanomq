// Tiny mDNS advertiser that registers the NanoMQ broker as _mqtt._tcp:1883
// with the system mdnsd via libmdnssd, then services events forever. Started
// by init from nanomq-mdns.rc once mdnsd is up.

#define LOG_TAG "nanomq-mdns"

#include <android/log.h>
#include <arpa/inet.h>
#include <dns_sd.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,  LOG_TAG, __VA_ARGS__)

static DNSServiceRef g_ref;

static void on_register(DNSServiceRef sd_ref, DNSServiceFlags flags,
                        DNSServiceErrorType err, const char *name,
                        const char *regtype, const char *domain, void *ctx) {
    (void)sd_ref; (void)flags; (void)ctx;
    if (err != kDNSServiceErr_NoError) {
        LOGE("DNSServiceRegister callback err=%d", err);
        return;
    }
    LOGI("registered %s.%s%s", name, regtype, domain);
}

static void on_signal(int sig) {
    (void)sig;
    if (g_ref) DNSServiceRefDeallocate(g_ref);
    _exit(0);
}

int main(void) {
    DNSServiceErrorType err = DNSServiceRegister(
        &g_ref,
        /* flags     */ 0,
        /* interface */ kDNSServiceInterfaceIndexAny,
        /* name      */ "NanoMQ",
        /* regtype   */ "_mqtt._tcp",
        /* domain    */ NULL,
        /* host      */ NULL,
        /* port (NBO)*/ htons(1883),
        /* txtLen    */ 0,
        /* txtRecord */ NULL,
        /* callback  */ on_register,
        /* context   */ NULL);

    if (err != kDNSServiceErr_NoError) {
        LOGE("DNSServiceRegister failed: %d", err);
        return 1;
    }

    signal(SIGTERM, on_signal);
    signal(SIGINT,  on_signal);

    for (;;) {
        DNSServiceErrorType e = DNSServiceProcessResult(g_ref);
        if (e != kDNSServiceErr_NoError) {
            LOGE("DNSServiceProcessResult: %d", e);
            DNSServiceRefDeallocate(g_ref);
            return 1;
        }
    }
}
