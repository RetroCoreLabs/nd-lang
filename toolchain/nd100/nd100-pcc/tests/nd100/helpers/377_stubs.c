int fseek() { return 0; }
int perror() { return 0; }
int fprintf() { return 0; }
int fflush() { return 0; }
int freopen() { return 0; }
int _filbuf() { return -1; }
char _ctype_[129];
struct _iobuf { int _cnt; char *_ptr; char *_base; int _bufsiz; short _flag; char _file; };
struct _iobuf _iob[3];
