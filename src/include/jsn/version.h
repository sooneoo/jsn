#ifndef _JSN_VERSION_H_
#define _JSN_VERSION_H_

typedef struct {
    unsigned short major;
    unsigned short minor;
    unsigned short patch;
} Jsn_Version;


#define jsn_version() (Jsn_Version) {       \
    .major = 1                              \
    , .minor = 1                            \
    , .patch = 0                            \
}


#endif


