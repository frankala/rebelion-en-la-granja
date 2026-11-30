#pragma once
#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>
#include <vector>

#pragma managed(push, off)
namespace SigiloGeo {

struct Punto {
    float x, y;
    Punto operator+(Punto p) const { return {x+p.x,y+p.y}; }
    Punto operator-(Punto p) const { return {x-p.x,y-p.y}; }
    Punto operator*(float s) const { return {x*s,y*s}; }
};
inline float Producto(Punto a,Punto b) { return a.x*b.x+a.y*b.y; }
inline float Cruz(Punto a,Punto b) { return a.x*b.y-a.y*b.x; }
inline float Dist2(Punto a,Punto b) { Punto d=a-b;return Producto(d,d); }
inline float Acotar(float n,float a,float b) { return std::max(a,std::min(n,b)); }

inline float DistanciaSegmento2(Punto p,Punto a,Punto b) {
    Punto v=b-a;
    float largo=Producto(v,v);
    return Dist2(p,largo>0?a+v*Acotar(Producto(p-a,v)/largo,0,1):a);
}
inline bool Cruzan(Punto a,Punto b,Punto c,Punto d) {
    Punto ab=b-a,cd=d-c;
    float den=Cruz(ab,cd);
    if(std::abs(den)<0.00001f)return false;
    float t=Cruz(c-a,cd)/den,u=Cruz(c-a,ab)/den;
    return t>=0 && t<=1 && u>=0 && u<=1;
}

struct Poligono {
    std::vector<Punto> puntos;
    float x0,y0,x1,y1;
    Poligono(std::vector<Punto> vertices) : puntos(std::move(vertices)) {
        x0=x1=puntos.front().x;y0=y1=puntos.front().y;
        for(Punto p:puntos) {
            x0=std::min(x0,p.x); x1=std::max(x1,p.x);
            y0=std::min(y0,p.y); y1=std::max(y1,p.y);
        }
    }
    bool CruzaCaja(float left,float top,float right,float bottom) const {
        return right>=x0 && left<=x1 && bottom>=y0 && top<=y1;
    }
    bool Contiene(Punto p) const {
        if(!CruzaCaja(p.x,p.y,p.x,p.y))return false;
        bool dentro=false;
        for(size_t i=0,j=puntos.size()-1;i<puntos.size();j=i++) {
            Punto a=puntos[j],b=puntos[i];
            if((a.y>p.y)!=(b.y>p.y) && p.x<a.x+(b.x-a.x)*(p.y-a.y)/(b.y-a.y))
                dentro=!dentro;
        }
        return dentro;
    }
    bool BordeCerca(Punto p,float radio) const {
        if(!CruzaCaja(p.x-radio,p.y-radio,p.x+radio,p.y+radio))return false;
        for(size_t i=0,j=puntos.size()-1;i<puntos.size();j=i++)
            if(DistanciaSegmento2(p,puntos[j],puntos[i])<radio*radio)return true;
        return false;
    }
    bool BordeCruzaPaso(Punto a,Punto b,Punto minimo,Punto maximo,float radio2) const {
        for(size_t i=0,j=puntos.size()-1;i<puntos.size();j=i++) {
            Punto c=puntos[j],d=puntos[i];
            if(std::max(c.x,d.x)<minimo.x||std::min(c.x,d.x)>maximo.x||
               std::max(c.y,d.y)<minimo.y||std::min(c.y,d.y)>maximo.y)continue;
            if(Cruzan(a,b,c,d) || DistanciaSegmento2(a,c,d)<radio2 || DistanciaSegmento2(b,c,d)<radio2 ||
               DistanciaSegmento2(c,a,b)<radio2 || DistanciaSegmento2(d,a,b)<radio2)return true;
        }
        return false;
    }
    float Fraccion(Punto desde,Punto delta,float hasta) const {
        Punto fin=desde+delta*hasta;
        if(!CruzaCaja(std::min(desde.x,fin.x),std::min(desde.y,fin.y),
                      std::max(desde.x,fin.x),std::max(desde.y,fin.y)))return hasta;
        if(Contiene(desde))return 0;
        for(size_t i=0,j=puntos.size()-1;i<puntos.size();j=i++) {
            Punto a=puntos[j]-desde,b=puntos[i]-puntos[j];
            float den=Cruz(delta,b);
            if(std::abs(den)<0.00001f)continue;
            float t=Cruz(a,b)/den,u=Cruz(a,delta)/den;
            if(t>=0 && t<hasta && u>=0 && u<=1)hasta=t;
        }
        return hasta;
    }
};
struct Solido {
    Poligono poligono;
    bool vista,tiro;
};
class Mapa {
public:
    explicit Mapa(std::vector<Punto> borde) : limites(std::move(borde)) {}
    Poligono limites;
    std::vector<Solido> solidos;

    bool Libre(Punto p,float radio) const {
        if(!limites.Contiene(p) || limites.BordeCerca(p,radio))return false;
        Punto minimo={p.x-radio,p.y-radio},maximo={p.x+radio,p.y+radio};
        for(const auto& s:solidos) {
            const auto& poligono=s.poligono;
            if(poligono.CruzaCaja(minimo.x,minimo.y,maximo.x,maximo.y) &&
               (poligono.Contiene(p) || poligono.BordeCerca(p,radio)))return false;
        }
        return true;
    }
    bool Paso(Punto a,Punto b,float radio) const {
        if(!limites.Contiene(a) || !limites.Contiene(b))return false;
        Punto minimo={std::min(a.x,b.x)-radio,std::min(a.y,b.y)-radio};
        Punto maximo={std::max(a.x,b.x)+radio,std::max(a.y,b.y)+radio};
        float radio2=radio*radio;
        if(limites.BordeCruzaPaso(a,b,minimo,maximo,radio2))return false;
        for(const auto& s:solidos) {
            const auto& poligono=s.poligono;
            if(poligono.CruzaCaja(minimo.x,minimo.y,maximo.x,maximo.y) &&
               (poligono.Contiene(a) || poligono.Contiene(b) ||
                poligono.BordeCruzaPaso(a,b,minimo,maximo,radio2)))return false;
        }
        return true;
    }
    float Rayo(Punto a,Punto b,bool bala) const {
        if(!limites.Contiene(a))return 0;
        Punto delta=b-a;
        float fin=1;
        for(size_t i=0,j=limites.puntos.size()-1;i<limites.puntos.size();j=i++) {
            Punto v=limites.puntos[i]-limites.puntos[j],d=limites.puntos[j]-a;
            float den=Cruz(delta,v);
            if(std::abs(den)<0.00001f)continue;
            float t=Cruz(d,v)/den,u=Cruz(d,delta)/den;
            if(t>=0 && t<fin && u>=0 && u<=1)fin=t;
        }
        for(const auto& s:solidos)
            if(bala?s.tiro:s.vista)fin=s.poligono.Fraccion(a,delta,fin);
        return fin;
    }
};

class Navegacion {
    const Mapa& mapa;
    float radio;
    static constexpr int celda=12;
    int columnas,filas;
    std::vector<unsigned char> enlaces, transitable;
    std::vector<int> previo, visita;
    std::vector<float> costos;
    int turno=0;
    static constexpr int dx[8]={1,0,-1,0,1,-1,-1,1};
    static constexpr int dy[8]={0,1,0,-1,1,1,-1,-1};
    struct Candidato {
        float prioridad,costo;
        int nodo;
        bool operator<(const Candidato& otro) const { return prioridad>otro.prioridad; }
    };

    Punto Centro(int i) const {
        return {static_cast<float>((i%columnas)*celda+celda/2),
                static_cast<float>((i/columnas)*celda+celda/2)};
    }
    int Vecino(int i,int k) const { return i+dx[k]+dy[k]*columnas; }
    int Anclar(Punto p,bool conectar) const {
        int x=static_cast<int>(p.x)/celda,y=static_cast<int>(p.y)/celda;
        float menor=std::numeric_limits<float>::infinity();
        int nodo=-1;
        for(int cy=std::max(0,y-4);cy<=std::min(filas-1,y+4);++cy)
            for(int cx=std::max(0,x-4);cx<=std::min(columnas-1,x+4);++cx) {
                int i=cy*columnas+cx;
                if(!transitable[i])continue;
                Punto centro=Centro(i);
                float d=Dist2(p,centro);
                if(d<menor && (!conectar || mapa.Paso(p,centro,radio))) {
                    menor=d;nodo=i;
                }
            }
        return nodo;
    }

public:
    Navegacion(const Mapa& geometria,float r,int ancho,int alto) :
        mapa(geometria),radio(r),columnas((ancho+celda-1)/celda),filas((alto+celda-1)/celda),
        enlaces(columnas*filas),transitable(enlaces.size()),previo(enlaces.size()),
        visita(enlaces.size()),costos(enlaces.size()) {
        int total=static_cast<int>(enlaces.size());
        for(int i=0;i<total;++i)transitable[i]=mapa.Libre(Centro(i),radio);
        for(int i=0;i<total;++i) {
            if(!transitable[i])continue;
            for(int k:{0,1,4,5}) {
                int nx=i%columnas+dx[k],ny=i/columnas+dy[k];
                if(nx<0||nx>=columnas||ny>=filas)continue;
                int vecino=Vecino(i,k);
                if(!transitable[vecino] || !mapa.Paso(Centro(i),Centro(vecino),radio))continue;
                enlaces[i]|=1<<k;
                enlaces[vecino]|=1<<(k+2);
            }
        }
    }

    std::vector<Punto> Camino(Punto inicio,Punto meta) {
        if(mapa.Paso(inicio,meta,radio))return {meta};
        int origen=Anclar(inicio,true);
        if(origen<0)return {};
        bool exacta=mapa.Libre(meta,radio);
        int objetivo=Anclar(meta,exacta);
        if(objetivo<0 && exacta){exacta=false;objetivo=Anclar(meta,false);}
        if(objetivo<0)return {};
        if(turno==std::numeric_limits<int>::max()){
            std::fill(visita.begin(),visita.end(),0);turno=0;
        }
        ++turno;
        auto estimado=[&](int i) { return std::sqrt(Dist2(Centro(i),Centro(objetivo))); };
        std::priority_queue<Candidato> abiertos;
        abiertos.push({estimado(origen),0,origen});
        visita[origen]=turno;previo[origen]=-1;costos[origen]=0;
        int mejor=origen;float cercano=Dist2(Centro(origen),meta);
        while(!abiertos.empty()) {
            Candidato a=abiertos.top();abiertos.pop();
            if(a.costo>costos[a.nodo])continue;
            float d=Dist2(Centro(a.nodo),meta);
            if(d<cercano){cercano=d;mejor=a.nodo;}
            if(a.nodo==objetivo){mejor=objetivo;break;}
            for(int k=0;k<8;++k) {
                if(!(enlaces[a.nodo]&(1<<k)))continue;
                int n=Vecino(a.nodo,k);
                float costo=a.costo+(k<4?static_cast<float>(celda):celda*1.41421356f);
                if(visita[n]==turno && costo>=costos[n])continue;
                visita[n]=turno;previo[n]=a.nodo;costos[n]=costo;
                abiertos.push({costo+estimado(n),costo,n});
            }
        }
        std::vector<Punto> crudo;
        if(exacta && mejor==objetivo)crudo.push_back(meta);
        for(int n=mejor;n!=-1;n=previo[n])crudo.push_back(Centro(n));
        std::reverse(crudo.begin(),crudo.end());
        std::vector<Punto> ruta;
        Punto pos=inicio;
        for(size_t i=0;i<crudo.size();) {
            size_t j=crudo.size()-1;
            while(j>i && !mapa.Paso(pos,crudo[j],radio))--j;
            pos=crudo[j];ruta.push_back(pos);i=j+1;
        }
        return ruta;
    }
};

}
#pragma managed(pop)
