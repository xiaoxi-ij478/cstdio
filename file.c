#include <stdbool.h>
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

enum {
    EOF = -1
};

typedef struct FILE {
    unsigned mode;
    int fd;
    unsigned rpos, wpos;
    bool err, eof;
    struct FILE *next;
} FILE;

FILE **global_files_list = NULL;
unsigned global_files_list_length = 0;

static unsigned file_fp_fd_count(int fd)
{
    unsigned ret = 0;

    if (global_files_list_length <= fd || !global_files_list[fd])
        return ret;

    for (FILE *fp = global_files_list[fd]; fp; fp = fp->next, ret++);

    return ret;
}

static int file_fp_append(FILE *fp)
{
    if (!fp)
        return 1;

    if (global_files_list_length <= fp->fd) {
        // space not available, reallocate
        if (
            !(global_files_list = realloc(global_files_list, sizeof(FILE *) * (fp->fd + 1)))
        )
            return 1;

        // clear newly allocated buffer
        memset(
            &global_files_list[global_files_list_length],
            0,
            sizeof(FILE *) * (fp->fd + 1 - global_files_list_length)
        );
    }

    // insert it after the final fp
    if (!global_files_list[fp->fd])
        global_files_list[fp->fd] = fp;

    else {
        FILE *finalfp = global_files_list[fp->fd];

        while (finalfp->next)
            finalfp = finalfp->next;

        finalfp->next = fp;
        fp->next = NULL;
    }

    return 0;
}

static int file_fp_delete(FILE *fp)
{
    if (file_fp_delete_no_free(fp))
        return 1;

    free(fp);
    return 0;
}

static int file_fp_delete_no_free(FILE *fp)
{
    if (!fp)
        return 0;

    if (!global_files_list[fp->fd])
        // an invalid fp (it does not exist)
        return 1;

    // find node before it
    FILE *beforefp = global_files_list[fp->fd];

    if (beforefp == fp)
        global_files_list[fp->fd] = global_files_list[fp->fd]->next;

    else {
        while (beforefp->next && beforefp->next != fp)
            beforefp = beforefp->next;

        if (!beforefp->next)
            // still invalid
            return 1;

        beforefp->next = beforefp->next->next;
    }

    return 0;
}

static inline bool file_mode_is_r(const FILE *const fp)
{
    if (!fp)
        return false;

    return (fp->mode & 0x3) == 0x0;
}

static inline bool file_mode_is_w(const FILE *const fp)
{
    if (!fp)
        return false;

    return (fp->mode & 0x3) == 0x1;
}

static inline bool file_mode_is_a(const FILE *const fp)
{
    if (!fp)
        return false;

    return (fp->mode & 0x3) == 0x2;
}

static inline bool file_mode_is_u(const FILE *const fp)
{
    if (!fp)
        return false;

    return (fp->mode >> 2 & 0x1) == 0x1;
}

static inline bool file_can_r(const FILE *const fp)
{
    if (!fp)
        return false;

    return file_mode_is_r(fp) || file_mode_is_u(fp);
}

static inline bool file_can_w(const FILE *const fp)
{
    if (!fp)
        return false;

    return file_mode_is_w(fp) || file_mode_is_u(fp);
}

FILE *fopen(const char *filename, const char *mode)
{
    bool r = strchr(mode, 'r');
    bool w = strchr(mode, 'w');
    bool a = strchr(mode, 'a');
    bool u = strchr(mode, 'u');
    bool x = strchr(mode, 'x');

    if (strspn(mode, "rwa+xbt") != strlen(mode)) {
        // fprintf(stderr,"invalid mode specification");
        return NULL;
    }

    switch (r << 2 | w << 1 | a) {
        case 4:
        case 2:
        case 1:
            break;

        default:
            //fprintf(stderr,"exactly only one of r and w and a must exist");
            return NULL;
    }

    unsigned openflag = 0;
    unsigned cmode = S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH | S_IWOTH;

    if (u) {
        openflag |= O_RDWR;

        if (w)
            openflag |= O_CREAT | O_TRUNC;

        else if (a)
            openflag |= O_CREAT | O_APPEND;

    } else if (r)
        openflag |= O_RDONLY;

    else if (w)
        openflag |= O_WRONLY | O_CREAT | O_TRUNC;

    else if (a)
        openflag |= O_WRONLY | O_CREAT | O_APPEND;

    if (x)
        openflag |= O_EXCL;

    int fd = open(filename, openflag, cmode);

    if (fd == -1) {
        //perror("open");
        return NULL;
    }

    FILE *retfp = malloc(sizeof(FILE));
    retfp->mode = u << 2 | (r ? 0x0 : w ? 0x1 : /* a ? */ 0x2 /* : */);
    retfp->fd = fd;
    retfp->rpos = retfp->wpos = 0;
    retfp->err = retfp->eof = false;

    if (file_fp_append(retfp))
        abort();

    return retfp;
}

FILE *freopen(const char *filename, const char *mode, FILE *stream)
{
    bool r = strchr(mode, 'r');
    bool w = strchr(mode, 'w');
    bool a = strchr(mode, 'a');
    bool u = strchr(mode, 'u');
    bool x = strchr(mode, 'x');

    if (strspn(mode, "rwa+xbt") != strlen(mode)) {
        // fprintf(stderr,"invalid mode specification");
        return NULL;
    }

    switch (r << 2 | w << 1 | a) {
        case 4:
        case 2:
        case 1:
            break;

        default:
            //fprintf(stderr,"exactly only one of r and w and a must exist");
            return NULL;
    }

    unsigned openflag = 0;
    unsigned cmode = S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH | S_IWOTH;

    if (u) {
        openflag |= O_RDWR;

        if (w)
            openflag |= O_CREAT | O_TRUNC;

        else if (a)
            openflag |= O_CREAT | O_APPEND;

    } else if (r)
        openflag |= O_RDONLY;

    else if (w)
        openflag |= O_WRONLY | O_CREAT | O_TRUNC;

    else if (a)
        openflag |= O_WRONLY | O_CREAT | O_APPEND;

    if (x)
        openflag |= O_EXCL;

    int fd = open(filename, openflag, cmode);

    if (fd == -1) {
        //perror("open");
        return NULL;
    }

    // this func depends on fp->fd, so do not modify its info for now
    if (file_fp_delete_no_free(fp))
        abort();

    if (!file_fp_fd_count(fp->fd))
        close(fd);

    fp->mode = u << 2 | (r ? 0x0 : w ? 0x1 : /* a ? */ 0x2 /* : */);
    fp->fd = fd;
    fp->rpos = fp->wpos = 0;
    fp->err = fp->eof = false;

    if (file_fp_append(fp))
        abort();

    return fp;
}

int fclose(FILE *fp)
{
    if (!fp)
        return EOF;

    int fd = fp->fd;

    if (file_fp_delete(fp))
        abort();

    if (!file_fp_fd_count(fd))
        close(fd);

    return 0;
}

int feof(const FILE *const fp)
{
    return fp->eof;
}

int ferror(const FILE *const fp)
{
    return fp->err;
}

unsigned fread(void *ptr, unsigned size, unsigned count, FILE *fp)
{
    if (!fp || !file_can_r(fp))
        return 0;

    unsigned char *cptr = ptr;

    for (unsigned i = 0; i < count; i++) {
        int readsize = read(fp->fd, cptr, size);

        switch (readsize) {
            case -1:
                // error
                fp->err = true;
                return i;

            case 0:
                // eof
                fp->eof = true;
                return i;

            default:
                cptr += readsize;
                fp->rpos += readsize;
                break;
        }
    }

    return count;
}

unsigned fwrite(const void *ptr, unsigned size, unsigned count, FILE *fp)
{
    if (!fp || !file_can_w(fp))
        return 0;

    const unsigned char *cptr = ptr;

    for (unsigned i = 0; i < count; i++) {
        int writesize = write(fp->fd, cptr, size);

        switch (writesize) {
            case -1:
                // error
                fp->err = true;
                return i;

            case 0:
                // eof
                fp->eof = true;
                return i;

            default:
                cptr += writesize;
                fp->wpos += writesize;
                break;
        }
    }

    return count;
}
