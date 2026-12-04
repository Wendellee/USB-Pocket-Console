#ifndef POCKET_LFS_DEFINES_H_
#define POCKET_LFS_DEFINES_H_
/* All filesystem and file caches are supplied by the owner, never the heap. */
#define LFS_NO_MALLOC
#define LFS_NO_DEBUG
#define LFS_NO_WARN
#define LFS_NO_ERROR
#define LFS_NAME_MAX 63
#endif
