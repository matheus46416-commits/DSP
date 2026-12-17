#ifdef NDEBUG
#undef NDEBUG
#endif
#include "AlphaMask.h"
#include <random>
#include <cassert>
int main() {
    std::vector<unsigned char> rgba(4*4*4,0);
    auto put = [&](int x,int y,unsigned char a){rgba[4*((3-y)*4+x)+3]=a;};
    std::vector<QRect> bands,cached;
    QRegion region;
    put(1,0,255); put(1,1,3); put(2,1,2); put(3,3,255);
    dsp::alphaMaskBands(rgba.data(),{4,4},{4,4},1,bands);
    assert(dsp::refreshAlphaRegion(bands,cached,region));
    assert(region.contains(QPoint(1,0)) && region.contains(QPoint(1,1)));
    assert(!region.contains(QPoint(2,1)) && region.contains(QPoint(3,3)));
    assert(!dsp::refreshAlphaRegion(bands,cached,region));
    put(1,0,100); // opacity changes above threshold must reuse region
    dsp::alphaMaskBands(rgba.data(),{4,4},{4,4},1,bands);
    assert(!dsp::refreshAlphaRegion(bands,cached,region));
    put(1,0,0);
    dsp::alphaMaskBands(rgba.data(),{4,4},{4,4},1,bands);
    assert(dsp::refreshAlphaRegion(bands,cached,region));
    assert(!region.contains(QPoint(1,0)));
    dsp::alphaMaskBands(rgba.data(),{4,4},{2,2},2,bands);
    assert(dsp::refreshAlphaRegion(bands,cached,region));
    assert(region.contains(QPoint(0,0)) && region.contains(QPoint(1,1)));
    assert(!region.contains(QPoint(1,0)));
    std::fill(rgba.begin(),rgba.end(),0);
    dsp::alphaMaskBands(rgba.data(),{4,4},{4,4},1,bands);
    assert(dsp::refreshAlphaRegion(bands,cached,region));
    assert(!region.isEmpty() && !region.contains(QPoint(0,0)));
    assert(!dsp::refreshAlphaRegion(bands,cached,region));
    // Differential regression: exact old and fast masks at varying widths,
    // thresholds, transparent RGB, and DPR. Assertions are active in Release.
    std::mt19937 rng(941);
    for(int width : {1,7,8,9,15,16,17,63,64,65,280,1816}) {
        const QSize size(width,37);
        std::vector<unsigned char> input(size.width()*size.height()*4);
        for(int trial=0;trial<12;++trial) {
            for(size_t pos=0;pos<input.size();pos+=4) {
                for(int ch=0;ch<3;++ch) input[pos+ch]=static_cast<unsigned char>(rng());
                input[pos+3]=rng()%29==0?255:static_cast<unsigned char>(rng()%3);
            }
            if(input.size()>=32) input[31]=3;
            std::vector<QRect> oldBands,newBands;
            dsp::alphaMaskBands(input.data(),size,size,1.,oldBands,false);
            dsp::alphaMaskBands(input.data(),size,size,1.,newBands,true);
            assert(oldBands==newBands);
            // Compare the region itself to the raw alpha at every pixel.
            // An A/B scan comparison alone cannot detect a shared region bug.
            QRegion exact;std::vector<QRect> previous;
            dsp::refreshAlphaRegion(newBands,previous,exact);
            for(int y=0;y<size.height();++y)
                for(int x=0;x<size.width();++x)
                    assert(exact.contains(QPoint(x,y)) ==
                        (input[4*((size.height()-1-y)*size.width()+x)+3]>2));
            dsp::alphaMaskBands(input.data(),size,QSize((width+1)/2,19),2.,oldBands,false);
            dsp::alphaMaskBands(input.data(),size,QSize((width+1)/2,19),2.,newBands,true);
            assert(oldBands==newBands);
        }
    }
}
