#include "seqlist.h"
#include "bitset.h"
#include <cstdio>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "failed line %d: %s", __LINE__, #x); return 1; } } while(false)

int main() {
    SeqList<int> a;
    for (int i=0; i<256; ++i) a.append(i);
    CHECK(a.size()==256 && a.capacity()==256);
    a.append(a.first());
    CHECK(a.last()==0 && a.capacity()==512);
    a.insert(0, -1);
    a.insert(129, 500);
    CHECK(a[129]==500 && a[130]==128);
    a.removeAt(129);
    a.removeAt(0);
    a.removeAt(256);
    for (int i=0;i<256;++i) CHECK(a[i]==i);
    SeqList<SeqList<int>> frames{a,a};
    auto saved = frames;
    frames[0][0] = -1;
    frames.clear();
    CHECK(saved[0][0]==0 && saved[1].last()==255);
    saved = saved;
    auto moved = std::move(saved);
    CHECK(saved.isEmpty() && moved.size()==2);
    a.resize(1);
    a.resize(4);
    CHECK(a[3]==0);
    try { a.removeAt(4); return 1; } catch (const std::out_of_range &) {}
    try { a.insert(-1,2); return 1; } catch (const std::out_of_range &) {}
    BitSet<256> bits;
    CHECK(bits.none());
    for (int i : {0,63,64,127,128,191,192,255}) bits.set(i);
    CHECK(bits.count()==8);
    auto copy = bits;
    bits.reset(64);
    CHECK(bits[63] && !bits[64] && copy[64] && bits.count()==7);
    bits.reset();
    CHECK(bits.none() && copy.count()==8 && BitSet<6>(255).count()==6);
    try { bits.set(256); return 1; } catch (const std::out_of_range &) {}
    try { bits.reset(-1); return 1; } catch (const std::out_of_range &) {}
}
