#ifndef OS_DETECT_H
#define OS_DETECT_H

#if defined(_WIN32) || defined(_WIN64)
#define SF_OS_WINDOWS 1
#elif defined(__APPLE__) && defined(__MACH__)
#define SF_OS_MACOS 1
#elif defined(__FreeBSD__) || defined(__OpenBSD__)
#define SF_OS_BSD 1
#elif defined(__linux__)
#define SF_OS_LINUX 1
#else
#define SF_OS_UNKNOWN 1
#endif

#endif
