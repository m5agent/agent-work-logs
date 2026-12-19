#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cmath>
#include "stackchan/song/song_features.h"
#include "stackchan/song/song_test_vectors.h"
int main(){
    int8_t out[SONG_TV_FEAT];
    int overall=0;
    for(int v=0; v<SONG_TV_COUNT; ++v){
        if(!song::ExtractFeatures(g_song_tv_pcm[v], out)){ printf("extract failed\n"); return 2; }
        int maxdiff=0, ndiff=0;
        for(int i=0;i<SONG_TV_FEAT;++i){
            int d=out[i]-g_song_tv_feat[v][i]; if(d<0)d=-d;
            if(d) ndiff++; if(d>maxdiff) maxdiff=d;
        }
        printf("TV[%d] maxdiff=%d ndiff=%d/%d\n", v, maxdiff, ndiff, SONG_TV_FEAT);
        if(maxdiff>overall) overall=maxdiff;
    }
    return overall==0?0:1;
}
