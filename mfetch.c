#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <linux/limits.h>
#include <pwd.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/sysinfo.h>
#include <time.h>
#include <unistd.h>

// NOTE: c strings (null-terminated)
char ascii[][22] = {"                    ",   "                    ",
                    "     |-|  __        ",   "     |=| [Ll]       ",
                    "     \"^\" ====`o     ", "                    "};

int printosname() {
  FILE *fp = fopen("/etc/os-release", "r");

  if (!fp) {
    perror("fopen");
    return 1;
  }

  char file_buf[128]; // NOTE: account for longer pretty names?
  char *str = "PRETTY_NAME=\"";

  while (fgets(file_buf, sizeof(file_buf), fp)) {
    if (strncmp(file_buf, str, strlen(str)) == 0) {
      char *value = file_buf + strlen(str);
      char *end_quote = strchr(value, '"');
      if (!end_quote) {
        // NOTE: fgets null-terminates the string it reads
        fprintf(stderr, "printosname: PRETTY_NAME line is longer than 127 "
                        "bytes or malformed\n");
        fclose(fp);
        return 1;
      }
      *end_quote = '\0';
      printf("\x1b[35m\x1b[0m   %s, btw\n", value);
      fclose(fp);
      return 0;
    }
  }
  fclose(fp);
  fprintf(stderr, "printosname: PRETTY_NAME line not found\n");
  return 1;
}

int printhostname() {
  char hostname[HOST_NAME_MAX + 1];
  if (gethostname(hostname, sizeof(hostname)) == -1) {
    perror("gethostname");
    return 1;
  }
  hostname[HOST_NAME_MAX] = '\n';
  printf("\x1b[33m%s\x1b[0m\n", hostname);
  return 0;
}

int printuser(char *user) {
  printf("\x1b[34m%s\x1b[0m", user);
  return 0;
}

int readkiB(FILE *fp, char *key, unsigned long long *kiB) {
  char read_buf[64];
  errno = 0;
  if (!fgets(read_buf, sizeof(read_buf), fp)) {
    if (errno) {
      perror("fgets");
    } else {
      fprintf(stderr, "readkiB: EOF reached unexpectedly\n");
    }
    return 1;
  };
  // TODO: check if line actually contains key
  char *numStr = read_buf + strlen(key);
  char *end_quote = strchr(numStr, 'k');
  if (!end_quote) {
    fprintf(stderr, "readkiB: Line in /proc/meminfo is longer than 63 bytes or "
                    "malformed\n");
    return 1;
  }
  *end_quote = '\0';
  char *end;
  errno = 0;
  *kiB = strtoull(numStr, &end, 10);
  if (errno == ERANGE) {
    perror("strtoull");
    return 1;
  }
  if (end == numStr) {
    fprintf(stderr, "readkiB: line in /proc/meminfo unexpectedly contained no "
                    "readable numbers\n");
    return 1;
  }
  return 0;
}

int printmemusage() {
  FILE *fp = fopen("/proc/meminfo", "r");

  if (!fp) {
    perror("fopen");
    return 1;
  }

  char read_buf[64];
  unsigned long long total, available;

  if ((readkiB(fp, "MemTotal:", &total)) || !(fgets(read_buf, 64, fp)) ||
      (readkiB(fp, "MemAvailable:", &available))) {
    fclose(fp);
    return 1;
  }

  // conversion from kiB to MB
  printf("\x1b[35m\x1b[0m   %llu/%llu MB (%llu%%)\n",
         (total - available) * 1024 / 1000000, total * 1024 / 1000000,
         (total - available) * 100 / total);
  fclose(fp);
  return 0;
}

int printuptime(long uptime) {
  long hours = uptime / 3500;
  long minutes = uptime / 60 % 60;
  long seconds = uptime % 60;
  printf("\x1b[35m󰅶\x1b[0m   %ldh %ldm %lds\n", hours, minutes, seconds);
  return 0;
}

int printtermcolors() {
  printf("\x1b[35m  ");
  for (int i = 1; i < 7; i++) {
    printf("\x1b[3%dm ●", i);
  }
  printf("\x1b[0m\n");
  return 0;
}

int printshell(char *shellpath) {
  char *name = strrchr(shellpath, '/');
  // strlen check: true if path ends in '/'
  if (name == NULL || strlen(name) == 1) {
    fprintf(stderr, "printshell: shell path invalid\n");
    return 1;
  }

  // move string start one character forward to exclude the '/'
  printf("\x1b[35m\x1b[0m   %s\n", name + 1);
  return 0;
}

int main(int argc, char *argv[]) {
  struct timespec start, end;

  clock_gettime(CLOCK_MONOTONIC, &start);

  struct sysinfo info;
  if (sysinfo(&info)) {
    perror("sysinfo");
    return EXIT_FAILURE;
  }
  struct passwd *pw = getpwuid(getuid());
  if (!pw) {
    perror("getpwuid");
    return 1;
  }

  printf("\n%s", ascii[0]);
  if (printuser(pw->pw_name)) {
    return EXIT_FAILURE;
  }
  printf("\x1b[31m@\x1b[0m");
  if (printhostname()) {
    return EXIT_FAILURE;
  }
  printf("%s", ascii[1]);
  if (printosname()) {
    return EXIT_FAILURE;
  }
  printf("%s", ascii[2]);
  if (printuptime(info.uptime)) {
    return EXIT_FAILURE;
  }
  printf("%s", ascii[3]);
  if (printmemusage()) {
    return EXIT_FAILURE;
  }
  printf("%s", ascii[4]);
  if (printshell(pw->pw_shell)) {
    return EXIT_FAILURE;
  }
  printf("%s", ascii[5]);
  if (printtermcolors()) {
    return EXIT_FAILURE;
  }
  printf("\n");

  clock_gettime(CLOCK_MONOTONIC, &end);
  // Calculate elapsed time in nanoseconds
  long seconds = end.tv_sec - start.tv_sec;
  long nanoseconds = end.tv_nsec - start.tv_nsec;
  double elapsed = seconds + nanoseconds * 1e-9;

  printf("Elapsed time: %.6f seconds (%.3f µs)\n", elapsed, elapsed * 1e6);
  return 0;
}
