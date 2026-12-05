// WaveEdit extension, GPL-3.0-or-later; see upstream LICENSE.txt.
#pragma once
#include "WaveEdit.hpp"
#include <algorithm>
#include <numeric>

namespace waveedit_extended {
inline float randomValue() { return randf() > 0.5f ? powf(randf(), 2.f) : 0.f; }
inline bool any(const bool* mask) {
    for (int e=0; e<EFFECTS_LEN; ++e) if (mask[e]) return true;
    return false;
}
// continueFrom: optional effect values the first wave blends from (incremental mode),
// used to continue a walk outward from the active wave in the other direction.
inline void randomize(Bank& bank, int first, int last, const bool* mask, bool incremental, float amount, const float* continueFrom = nullptr) {
    if (!any(mask)) return;
    first=clampi(first,0,BANK_LEN-1); last=clampi(last,0,BANK_LEN-1);
    amount=clampf(amount,0.f,1.f);
    const int direction=first<=last?1:-1;
    float previous[EFFECTS_LEN]={};
    if (continueFrom) for (int e=0;e<EFFECTS_LEN;++e) previous[e]=continueFrom[e];
    for (int i=first;;i+=direction) {
        Wave& w=bank.waves[i];
        for (int e=0;e<EFFECTS_LEN;++e) if(mask[e]) {
            float target=randomValue();
            w.effects[e]=(!incremental || (i==first && !continueFrom))?target:crossf(previous[e],target,amount);
            previous[e]=w.effects[e];
        }
        w.updatePost();
        if(i==last) break;
    }
}
enum Order { SHAPE, SPECTRAL, RMS, PEAK, BRIGHTNESS, CROSSINGS, REVERSE, SHUFFLE };
inline float measure(const Wave& w, Order mode) {
    double total=0, weighted=0; float peak=0;
    if (mode==BRIGHTNESS) {
        for(int k=1;k<w.length/2;++k) { const double a=w.postHarmonics[k]; total+=a; weighted+=k*a; }
        return total>1e-10?float(weighted/total):0.f;
    }
    for(int k=0;k<w.length;++k) {
        float s=w.postSamples[k];
        if(mode==CROSSINGS) total+=(s>=0)!=(w.postSamples[(k+1)%w.length]>=0);
        else { total+=double(s)*s; peak=std::max(peak,fabsf(s)); }
    }
    return mode==PEAK?peak:mode==CROSSINGS?float(total):float(sqrt(total/w.length));
}
inline double distance(const Wave& a,const Wave& b,Order mode) {
    const int n=mode==SPECTRAL?a.length/2:a.length;
    const int begin=mode==SPECTRAL?1:0;
    const float* x=mode==SPECTRAL?a.postHarmonics:a.postSamples;
    const float* y=mode==SPECTRAL?b.postHarmonics:b.postSamples;
    double xx=0,yy=0,xy=0;
    for(int k=begin;k<n;++k){xx+=double(x[k])*x[k];yy+=double(y[k])*y[k];xy+=double(x[k])*y[k];}
    if(xx<1e-12 || yy<1e-12) return (xx<1e-12 && yy<1e-12)?0:2;
    return 1.0-std::max(-1.0,std::min(1.0,xy/sqrt(xx*yy)));
}
inline void reorder(Bank& bank,int first,int last,Order mode,bool descending=false,int seed=-1) {
    int lo=clampi(mini(first,last),0,BANK_LEN-1), hi=clampi(maxi(first,last),0,BANK_LEN-1);
    if(lo>=hi) return;
    std::vector<int> order(hi-lo+1); std::iota(order.begin(),order.end(),lo);
    if(mode==SHAPE || mode==SPECTRAL) {
        // Start at active waveform, greedily choose nearest remaining neighbour.
        std::swap(order[0],order[clampi(seed<0?first:seed,lo,hi)-lo]);
        for(size_t i=1;i<order.size();++i) {
            size_t best=i; double d=distance(bank.waves[order[i-1]],bank.waves[order[i]],mode);
            for(size_t j=i+1;j<order.size();++j) {
                double candidate=distance(bank.waves[order[i-1]],bank.waves[order[j]],mode);
                if(candidate<d){best=j;d=candidate;}
            }
            std::swap(order[i],order[best]);
        }
    } else if(mode==REVERSE) std::reverse(order.begin(),order.end());
    else if(mode==SHUFFLE) {
        for(size_t i=order.size()-1;i>0;--i) std::swap(order[i],order[size_t(rand())%(i+1)]);
    } else {
        float values[BANK_LEN]={};
        for(int i=lo;i<=hi;++i) values[i]=measure(bank.waves[i],mode);
        std::stable_sort(order.begin(),order.end(),[&](int a,int b){return descending?values[a]>values[b]:values[a]<values[b];});
    }
    std::vector<Wave> sorted; sorted.reserve(order.size());
    for(int i:order) sorted.push_back(bank.waves[i]);
    for(size_t i=0;i<order.size();++i) bank.waves[lo+int(i)]=sorted[i];
}
inline void addShapes() {
    CatalogCategory cat; cat.name="Extended Shapes";
    const char* names[]={"Sine","Triangle","Saw Up","Saw Down","Square","Pulse 10%","Pulse 25%","Pulse 75%","Half Sine","Full Rectified","Organ","Odd Harmonics","Even Harmonics","Hollow","FM 2:1","FM 3:1","FM 5:2","Phase Distorted","Folded Sine","Chirp","Ring 3:5","Windowed Sine","Staircase","Exponential Ramp","Log Ramp","Gaussian Pulse","Formant 3","Formant 7","Soft Square","Dual Saw","Sync 3.5","Seeded Noise"};
    const int n=MAX_WAVE_LEN;
    for(int k=0;k<int(sizeof(names)/sizeof(names[0]));++k){
        CatalogFile f; f.name=names[k]; f.samples.resize(n); unsigned int seed=123456789u;
        float peak=0;
        for(int i=0;i<n;++i){float t=float(i)/n, p=float(2*M_PI)*t, s=sinf(p), v=0;
            switch(k){
            case 0:v=s;break;case 1:v=1-4*fabsf(t-.5f);break;case 2:v=2*t-1;break;case 3:v=1-2*t;break;
            case 4:v=t<.5f?1:-1;break;case 5:v=t<.1f?1:-1;break;case 6:v=t<.25f?1:-1;break;case 7:v=t<.75f?1:-1;break;
            case 8:v=std::max(0.f,s);break;case 9:v=2*fabsf(s)-1;break;
            case 10:v=s+.5f*sinf(2*p)+.3f*sinf(3*p)+.2f*sinf(4*p);break;
            case 11:for(int h=1;h<=15;h+=2)v+=sinf(h*p)/h;break;
            case 12:for(int h=2;h<=16;h+=2)v+=sinf(h*p)/h;break;
            case 13:v=s-.6f*sinf(3*p)+.25f*sinf(5*p);break;
            case 14:v=sinf(p+2*sinf(2*p));break;case 15:v=sinf(p+3*sinf(3*p));break;case 16:v=sinf(2*p+2.5f*sinf(5*p));break;
            case 17:v=sinf(p+1.2f*sinf(p));break;case 18:v=sinf(5*s);break;case 19:v=sinf(p*(1+5*t));break;
            case 20:v=sinf(3*p)*sinf(5*p);break;case 21:v=sinf(5*p)*(.5f-.5f*cosf(p));break;
            case 22:v=roundf(4*s)/4;break;case 23:v=2*(expf(4*t)-1)/(expf(4.f)-1)-1;break;
            case 24:v=2*logf(1+15*t)/logf(16.f)-1;break;case 25:v=2*expf(-80*(t-.5f)*(t-.5f))-1;break;
            case 26:v=sinf(3*p)*(.5f-.5f*cosf(p));break;case 27:v=sinf(7*p)*(.5f-.5f*cosf(p));break;
            case 28:v=tanhf(4*s);break;case 29:v=(2*t-1)+.5f*(2*fmodf(2*t,1.f)-1);break;
            case 30:v=2*fmodf(3.5f*t,1.f)-1;break;case 31:seed=1664525u*seed+1013904223u;v=float(seed>>8)/8388607.5f-1;break;
            } f.samples[i]=v;peak=std::max(peak,fabsf(v));
        }
        if(peak>1)for(float& v:f.samples)v/=peak;
        cat.files.push_back(f);
    }
    catalogCategories.push_back(cat);
}
}
