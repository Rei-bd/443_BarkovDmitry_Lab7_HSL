#include "mainwindow.h"
#include <algorithm>
#include <cmath>

// ── RGB → HSL ─────────────────────────────────────────────────────────────────
HSL rgbToHsl(double r, double g, double b)
{
    double maxC = std::max({r,g,b}), minC = std::min({r,g,b});
    double l = 0.5*(maxC+minC);
    HSL hsl{0,0,l};
    double delta = maxC-minC;
    if (delta < 1e-10) return hsl;
    hsl.s = (l<=0.5) ? delta/(maxC+minC) : delta/(2.0-maxC-minC);
    if      (maxC==r) hsl.h = 60.0*(g-b)/delta + (g>=b ? 0.0 : 360.0);
    else if (maxC==g) hsl.h = 60.0*(b-r)/delta + 120.0;
    else              hsl.h = 60.0*(r-g)/delta + 240.0;
    return hsl;
}

static double hslCh(double p,double q,double t)
{
    if(t<0)t+=1; if(t>1)t-=1;
    if(t<1.0/6) return p+(q-p)*6*t;
    if(t<0.5)   return q;
    if(t<2.0/3) return p+(q-p)*(2.0/3-t)*6;
    return p;
}

void hslToRgb(const HSL &c, double &r, double &g, double &b)
{
    if(c.s<1e-10){r=g=b=c.l;return;}
    double q=(c.l<0.5)?c.l*(1+c.s):c.l+c.s-c.l*c.s;
    double p=2*c.l-q, hk=c.h/360.0;
    r=hslCh(p,q,hk+1.0/3); g=hslCh(p,q,hk); b=hslCh(p,q,hk-1.0/3);
}

// ── RGB → HSV ─────────────────────────────────────────────────────────────────
HSV rgbToHsv(double r, double g, double b)
{
    double maxC=std::max({r,g,b}), minC=std::min({r,g,b}), delta=maxC-minC;
    HSV hsv{0,0,maxC};
    if(maxC<1e-10) return hsv;
    hsv.s = 1.0 - minC/maxC;
    if(delta<1e-10) return hsv;
    if      (maxC==r) hsv.h=60*(g-b)/delta+(g>=b?0:360);
    else if (maxC==g) hsv.h=60*(b-r)/delta+120;
    else              hsv.h=60*(r-g)/delta+240;
    return hsv;
}

void hsvToRgb(const HSV &c, double &r, double &g, double &b)
{
    if(c.s<1e-10){r=g=b=c.v;return;}
    int hi=int(c.h/60)%6;
    double f=c.h/60-std::floor(c.h/60);
    double p=c.v*(1-c.s), q=c.v*(1-f*c.s), t=c.v*(1-(1-f)*c.s);
    switch(hi){
    case 0:r=c.v;g=t;  b=p;  break; case 1:r=q;  g=c.v;b=p;  break;
    case 2:r=p;  g=c.v;b=t;  break; case 3:r=p;  g=q;  b=c.v;break;
    case 4:r=t;  g=p;  b=c.v;break; default:r=c.v;g=p; b=q;  break;
    }
}

// ── Channel visualizations ────────────────────────────────────────────────────

// H → pseudo-colour (hue wheel: maps H value to a rainbow colour)
QImage buildHueChannel(const QImage &src, bool useHSV)
{
    QImage out(src.size(), QImage::Format_RGB32);
    for(int y=0;y<src.height();y++){
        const QRgb *s=reinterpret_cast<const QRgb*>(src.constScanLine(y));
        QRgb *d=reinterpret_cast<QRgb*>(out.scanLine(y));
        for(int x=0;x<src.width();x++){
            double r=qRed(s[x])/255.0, g=qGreen(s[x])/255.0, b=qBlue(s[x])/255.0;
            double h = useHSV ? rgbToHsv(r,g,b).h : rgbToHsl(r,g,b).h;
            // map hue to a colour using HSV(h,1,1)
            double ro,go,bo;
            hsvToRgb({h,1.0,1.0},ro,go,bo);
            d[x]=qRgb(int(ro*255),int(go*255),int(bo*255));
        }
    }
    return out;
}

// S → red-tinted greyscale (high S = red, low S = dark)
QImage buildSatChannel(const QImage &src, bool useHSV)
{
    QImage out(src.size(), QImage::Format_RGB32);
    for(int y=0;y<src.height();y++){
        const QRgb *s=reinterpret_cast<const QRgb*>(src.constScanLine(y));
        QRgb *d=reinterpret_cast<QRgb*>(out.scanLine(y));
        for(int x=0;x<src.width();x++){
            double r=qRed(s[x])/255.0, g=qGreen(s[x])/255.0, b=qBlue(s[x])/255.0;
            double sat = useHSV ? rgbToHsv(r,g,b).s : rgbToHsl(r,g,b).s;
            int v=int(sat*255);
            d[x]=qRgb(v, v/4, v/4);  // red-tinted
        }
    }
    return out;
}

// L or V → red-tinted greyscale (like the slides)
QImage buildLumChannel(const QImage &src, bool useHSV)
{
    QImage out(src.size(), QImage::Format_RGB32);
    for(int y=0;y<src.height();y++){
        const QRgb *s=reinterpret_cast<const QRgb*>(src.constScanLine(y));
        QRgb *d=reinterpret_cast<QRgb*>(out.scanLine(y));
        for(int x=0;x<src.width();x++){
            double r=qRed(s[x])/255.0, g=qGreen(s[x])/255.0, b=qBlue(s[x])/255.0;
            double lum = useHSV ? rgbToHsv(r,g,b).v : rgbToHsl(r,g,b).l;
            int v=int(lum*255);
            d[x]=qRgb(v, v/4, v/4);  // red-tinted (matches slide style)
        }
    }
    return out;
}
