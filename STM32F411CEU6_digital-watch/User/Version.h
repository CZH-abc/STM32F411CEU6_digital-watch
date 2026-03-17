#ifndef __VERSION_H
#define __VERSION_H

#define VERSION_MAJOR 2
#define VERSION_MINOR 4
#define VERSION_PATCH 4
#define VERSION_INFO ""

#define VERSION_AUTHOR_ENG_NAME   "321"
#define VERSION_AUTHOR_CN_NAME    "123"
#define VERSION_PROJECT_LINK      "https://github.com/No-Chicken/OV-Watch"

static inline int watch_version_major(void)
{
	return VERSION_MAJOR;
}

static inline int watch_version_minor(void)
{
	return VERSION_MINOR;
}

static inline int watch_version_patch(void)
{
	return VERSION_PATCH;
}

static inline const char *watch_version_info(void)
{
    return VERSION_INFO;
}

#endif
