/* Source-level field access for the two supported SDKs. */
#ifndef PSPLINK_PLATFORM_FIELDS_H
#define PSPLINK_PLATFORM_FIELDS_H
#ifdef PSPLINK_PSP_SDK
#define PSPLINK_MODULE_NAME(info) ((info).modname)
#define PSPLINK_MODULE_ATTR(info) ((info).modattribute)
#define PSPLINK_STAT_CTIME(stat) ((stat).st_ctime)
#define PSPLINK_STAT_ATIME(stat) ((stat).st_atime)
#define PSPLINK_STAT_MTIME(stat) ((stat).st_mtime)
#else
#define PSPLINK_MODULE_NAME(info) ((info).name)
#define PSPLINK_MODULE_ATTR(info) ((info).attribute)
#define PSPLINK_STAT_CTIME(stat) ((stat).sce_st_ctime)
#define PSPLINK_STAT_ATIME(stat) ((stat).sce_st_atime)
#define PSPLINK_STAT_MTIME(stat) ((stat).sce_st_mtime)
#endif
#endif
