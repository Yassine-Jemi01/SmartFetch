#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <ifaddrs.h>
#include <arpa/inet.h>
#include <net/if.h>
#include <sys/socket.h>
#include "sysinfo.h"
#include "collect.h"

void sf_collect_network_fields(SystemData *data) {
    struct ifaddrs *addresses = NULL;
    if (getifaddrs(&addresses) != 0) return;
    for (struct ifaddrs *item = addresses; item; item = item->ifa_next) {
        if (!item->ifa_addr || item->ifa_addr->sa_family != AF_INET) continue;
        if ((item->ifa_flags & IFF_LOOPBACK) != 0) continue;
        if ((item->ifa_flags & IFF_UP) == 0) continue;
        const struct sockaddr_in *addr = (const struct sockaddr_in *)item->ifa_addr;
        if (!inet_ntop(AF_INET, &addr->sin_addr, data->local_ip,
                       sizeof(data->local_ip))) continue;
        (void)snprintf(data->network_interface, sizeof(data->network_interface),
                       "%s", item->ifa_name);
        break;
    }
    freeifaddrs(addresses);
}
