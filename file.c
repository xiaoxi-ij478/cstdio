#include <stdbool.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>

struct FILE {
    unsigned mode;
    int fd;
    struct FILE *next;
};

FILE **global_files_list = NULL;
unsigned global_files_list_length = 0;

void file_fp_append(FILE *fp)
{
    if (!fp)
        return;

    if (global_files_list_length <= fp->fd) {
        // space not available, reallocate
        if (
            !(global_files_list = realloc(global_files_list, sizeof(FILE *) * (fp->fd + 1)))
        )
            abort();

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
}

void file_fp_delete(FILE *fp)
{
    if (!fp)
        return;

    if (!global_files_list[fp->fd]) {
        // an invalid fp (it does not exist)
        abort();
    }

    // find node before it
    FILE *beforefp = global_files_list[fp->fd];

    if (beforefp == fp)
        global_files_list[fp->fd] = global_files_list[fp->fd]->next;

    else {
        while (beforefp->next && beforefp->next != fp)
            beforefp = beforefp->next;

        if (!beforefp->next) {
            // still invalid
            abort();
        }

        beforefp->next = beforefp->next->next;
    }

    free(fp);
}

static inline bool file_is_r(const FILE *const fp)
{
    if (!fp)
        return;

    return fp->mode & 0x3 == 0x0;
}

static inline bool file_is_w(const FILE *const fp)
{
    if (!fp)
        return;

    return fp->mode & 0x3 == 0x1;
}

static inline bool file_is_a(const FILE *const fp)
{
    if (!fp)
        return;

    return fp->mode & 0x3 == 0x2;
}

static inline bool file_is_u(const FILE *const fp)
{
    if (!fp)
        return;

    return fp->mode >> 2 & 0x1 == 0x1;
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
    unsigned mode = S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH | S_IWOTH;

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

        int fd = open(filename, openflag,mode);
        if(fd==-1){
                //perror("open");
            return NULL;
        }
        FILE *retfp = malloc(sizeof(FILE));
        retfp
}
