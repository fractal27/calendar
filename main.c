
#include "calendar.h"


int main(int argc, char** argv){
       FILE* file;
       int ret;

       struct sstate state;
       if((ret = init(&state))) return ret;
       if(argc == 2){
              if((file = fopen(argv[1],"r"))){
                     load(&state,file,argv[1]);
              }
       }
       if((ret = mainloop(&state))) return ret;
       return finish(&state);
}

