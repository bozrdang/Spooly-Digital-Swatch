#include "services/board_image.h"
#include <cassert>
#include <cstdio>
int main(int argc,char **argv){
  assert(argc==3);
  for(int i=1;i<argc;i++){
    FILE *f=fopen(argv[i],"rb");assert(f);
    uint8_t b[127];size_t n;
    boardImageScanBegin();
    while((n=fread(b,1,sizeof(b),f))!=0)boardImageScanFeed(b,n);
    fclose(f);
    assert(boardImageScanAccepts()==(i==1));
  }
  puts("Accepts matching board image; rejects the other board.");
}
