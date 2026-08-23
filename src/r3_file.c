#include <glib.h>

#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

int g_file_get_contents (const char  *filename, char **contents, size_t *length, GError **error)
{  
  *contents = NULL;
  if (length) *length = 0;
  struct stat stat_buf;
  int fd = open (filename, O_RDONLY /*| O_BINARY  | O_CLOEXEC */);// O_BINARY useful on Cygwin
  if (fd < 0) return false;
  if (fstat (fd, &stat_buf) < 0){
    close(fd);
    return false;
  }
  if (stat_buf.st_size > 0 && S_ISREG (stat_buf.st_mode)) {
    size_t size = stat_buf.st_size;
    char* buf = malloc (size+1);
    // printf(" load %zu b\n", size);
    size_t offs=0;
    do {
      int chunk = read(fd, buf+offs, size-offs);
      if (chunk<=0) break;
      offs += chunk;
    } while (offs < size);
    *contents = buf;
    buf[size] = '\0';
    if (length) *length = size;
    close(fd);
    return true;
  }
  return false;
}
int g_file_set_contents (const char  *filename, const char *contents, ssize_t length, GError **error){
  int res = 0;
  int flags =  O_CREAT | O_WRONLY | O_TRUNC;
#if defined(__linux__) // может быть POSIX
  int fp = open(filename, flags, 0644);
#else
  int fp = open(filename, flags);
#endif
  if (fp>=0){
    // разделить на сегменты?
      res = write(fp, contents, length);
      close(fp);
  }
  return 0;
}
int g_file_test (const char *filename, GFileTest test)
{
    if ((test & G_FILE_TEST_EXISTS) && (access (filename, F_OK) == 0))
        return true;

    if (test & (G_FILE_TEST_IS_REGULAR |
	      G_FILE_TEST_IS_DIR |
	      G_FILE_TEST_IS_EXECUTABLE))
    {
        struct stat s;
      
        if (stat (filename, &s) == 0)
	    {
            if ((test & G_FILE_TEST_IS_REGULAR) && S_ISREG (s.st_mode))
	            return true;
		    if ((test & G_FILE_TEST_IS_DIR) && S_ISDIR (s.st_mode))
	            return true;
	  /* The extra test for root when access (file, X_OK) succeeds.  */
            if ((test & G_FILE_TEST_IS_EXECUTABLE) &&
                ((s.st_mode & S_IXOTH) ||
                (s.st_mode & S_IXUSR) ||
                (s.st_mode & S_IXGRP)))
                return true;
	    }
    }
    return false;
}