// Simple grep.  Only supports ^ . * $ operators.

#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "user/user.h"

char buf[1024];
int match(char*, char*);
int ignore_case = 0;  // 标记大小写不敏感（0：敏感）

char lower(char c) {
  if (c >= 'A' && c <= 'Z') {
    return c + ('a' - 'A');  
  }
  return c; 
}

void
grep(char *pattern, int fd)
{
  int n, m;
  char *p, *q;

  m = 0;
  while((n = read(fd, buf+m, sizeof(buf)-m-1)) > 0){
    m += n;
    buf[m] = '\0';
    p = buf;
    while((q = strchr(p, '\n')) != 0){
      *q = 0;
      if(match(pattern, p)){
        *q = '\n';
        write(1, p, q+1 - p);
      }
      p = q+1;
    }
    if(m > 0){
      m -= p - buf;
      memmove(buf, p, m);
    }
  }
}

int
main(int argc, char *argv[])
{
  int fd, i;
  char *pattern;

  if (argc >= 2 && argv[1][0] == '-' && argv[1][1] == 'i' && argv[1][2] == '\0') {
    ignore_case = 1;  // 大小写不敏感
    pattern = argv[2];  
    if (argc == 2) {  
      grep(pattern, 0);
      exit(0);
    } 
    // 多文件
    for (i = 3; i < argc; i++) {
      if ((fd = open(argv[i], O_RDONLY)) < 0) {
        printf("grep: cannot open %s\n", argv[i]);
        exit(1);
      }
      grep(pattern, fd);
      close(fd);
    }
  } else {
    if(argc <= 1){
      fprintf(2, "usage: grep pattern [file ...]\n");
      exit(1);
    }
    pattern = argv[1];

    if(argc <= 2){
      grep(pattern, 0);
      exit(0);
    }

    for(i = 2; i < argc; i++){
      if((fd = open(argv[i], O_RDONLY)) < 0){
        printf("grep: cannot open %s\n", argv[i]);
        exit(1);
      }
      grep(pattern, fd);
      close(fd);
    }
    exit(0);
  }
}

// Regexp matcher from Kernighan & Pike,
// The Practice of Programming, Chapter 9, or
// https://www.cs.princeton.edu/courses/archive/spr09/cos333/beautiful.html

int matchhere(char*, char*);
int matchstar(int, char*, char*);

int
match(char *re, char *text)
{
  char re2[1024], text2[1024];
  int i;
  
  for (i = 0; re[i] != '\0' && i < sizeof(re2)-1; i++) {
    if (ignore_case == 1) { 
      re2[i] = lower(re[i]);
    } else {
      re2[i] = re[i];
    }
  }
  re2[i] = '\0';  

  for (i = 0; text[i] != '\0' && i < sizeof(text2)-1; i++) {
    if (ignore_case == 1) {
      text2[i] = lower(text[i]);
    } else {
      text2[i] = text[i];
    }
  }
  text2[i] = '\0';
  
  if(re2[0] == '^')
    return matchhere(re2+1, text2);
  char *t = text2;
  do{  // must look at empty string
    if(matchhere(re2, t))
      return 1;
  }while(*t++ != '\0');
  return 0;
}

// matchhere: search for re at beginning of text
int matchhere(char *re, char *text)
{
  if(re[0] == '\0')
    return 1;
  if(re[1] == '*')
    return matchstar(re[0], re+2, text);
  if(re[0] == '$' && re[1] == '\0')
    return *text == '\0';
  if(*text!='\0' && (re[0]=='.' || re[0]==*text))
    return matchhere(re+1, text+1);
  return 0;
}

// matchstar: search for c*re at beginning of text
int matchstar(int c, char *re, char *text)
{
  do{  // a * matches zero or more instances
    if(matchhere(re, text))
      return 1;
  }while(*text!='\0' && (*text++==c || c=='.'));
  return 0;
}

