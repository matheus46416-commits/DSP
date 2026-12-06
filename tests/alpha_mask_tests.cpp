#include "AlphaMask.h"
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
}
