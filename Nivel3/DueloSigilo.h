#pragma once
#include "../PantallaDerrota.h"
#include "../ArchivosJuego.h"
#include "GeometriaSigilo.h"

namespace NivelSigilo {

#pragma managed(push, off)
class LluviaDuelo {
    HWAVEOUT salida=nullptr;
    WAVEHDR buffer{};
    std::vector<short> muestras;
public:
    ~LluviaDuelo(){Detener();}
    void Iniciar() {
        if(salida!=nullptr)return;
        WAVEFORMATEX formato={WAVE_FORMAT_PCM,1,22050,44100,2,16,0};
        if(waveOutOpen(&salida,WAVE_MAPPER,&formato,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR) {
            salida=nullptr;return;
        }
        if(muestras.empty()) {
            muestras.resize(22050*6);
            unsigned estado=0x2e11074fu;
            float lento=0,rapido=0;
            for(size_t i=0;i<muestras.size();++i) {
                estado=1664525u*estado+1013904223u;
                float ruido=((estado>>16)/32768.0f)-1;
                rapido+=0.24f*(ruido-rapido);
                lento+=0.008f*(ruido-lento);
                float envolvente=std::min(1.0f,static_cast<float>(std::min(i,muestras.size()-1-i))/700.0f);
                muestras[i]=static_cast<short>(0.32f*envolvente*(rapido*4900+(ruido-rapido)*680+lento*7300));
            }
        }
        buffer={};
        buffer.lpData=reinterpret_cast<char*>(muestras.data());
        buffer.dwBufferLength=static_cast<DWORD>(muestras.size()*sizeof(short));
        if(waveOutPrepareHeader(salida,&buffer,sizeof(buffer))!=MMSYSERR_NOERROR){Detener();return;}
        buffer.dwFlags|=WHDR_BEGINLOOP|WHDR_ENDLOOP;
        buffer.dwLoops=0xffffffff;
        if(waveOutWrite(salida,&buffer,sizeof(buffer))!=MMSYSERR_NOERROR)Detener();
    }
    void Pausa(bool pausa) {
        if(salida!=nullptr) {
            if(pausa)waveOutPause(salida);
            else waveOutRestart(salida);
        }
    }
    void Detener() {
        if(salida==nullptr)return;
        waveOutReset(salida);
        if(buffer.dwFlags&WHDR_PREPARED)waveOutUnprepareHeader(salida,&buffer,sizeof(buffer));
        waveOutClose(salida);salida=nullptr;
    }
};
class CanalDoblaje {
    HWAVEOUT salida=nullptr;
    WAVEHDR cabecera{};
    std::vector<unsigned char> muestras;
public:
    ~CanalDoblaje() {
        Detener();
        if(salida!=nullptr)waveOutClose(salida);
    }
    void Detener() {
        if(salida!=nullptr && (cabecera.dwFlags&WHDR_PREPARED)) {
            if(!(cabecera.dwFlags&WHDR_DONE))waveOutReset(salida);
            waveOutUnprepareHeader(salida,&cabecera,sizeof(cabecera));
        }
    }
    void Reproducir(const unsigned char* audio,int longitud) {
        if(salida==nullptr) {
            WAVEFORMATEX formato={WAVE_FORMAT_PCM,1,44100,88200,2,16,0};
            if(waveOutOpen(&salida,WAVE_MAPPER,&formato,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR) {
                salida=nullptr;return;
            }
        }
        Detener();
        muestras.assign(audio,audio+longitud);
        cabecera={};
        cabecera.lpData=reinterpret_cast<char*>(muestras.data());
        cabecera.dwBufferLength=static_cast<DWORD>(muestras.size());
        if(waveOutPrepareHeader(salida,&cabecera,sizeof(cabecera))==MMSYSERR_NOERROR &&
           waveOutWrite(salida,&cabecera,sizeof(cabecera))!=MMSYSERR_NOERROR)Detener();
    }
    void Pausa(bool pausa) {
        if(salida!=nullptr) {
            if(pausa)waveOutPause(salida);
            else waveOutRestart(salida);
        }
    }
};

static unsigned PromediarPixeles(unsigned a,unsigned b) {
    return (a&b)+(((a^b)&0xfefefefeu)>>1);
}

static void AmpliarCuadro(const unsigned char* origen,int pasoOrigen,unsigned char* destino,int pasoDestino,int w,int h) {
    for(int y=0;y<h;++y) {
        const auto* a=reinterpret_cast<const unsigned*>(origen+y*pasoOrigen);
        const auto* b=reinterpret_cast<const unsigned*>(origen+(y+1<h?y+1:y)*pasoOrigen);
        auto* arriba=reinterpret_cast<unsigned*>(destino+(y*2)*pasoDestino);
        auto* abajo=reinterpret_cast<unsigned*>(destino+(y*2+1)*pasoDestino);
        for(int x=0;x<w;++x) {
            int vecino=x+1<w?x+1:x;
            unsigned derecha=PromediarPixeles(a[x],a[vecino]);
            arriba[x*2]=a[x];
            arriba[x*2+1]=derecha;
            abajo[x*2]=PromediarPixeles(a[x],b[x]);
            abajo[x*2+1]=PromediarPixeles(derecha,PromediarPixeles(b[x],b[vecino]));
        }
    }
}

#pragma managed(pop)


private enum class PlanNapoleon { Ninguno, Patrulla, Busca, Combate, Recarga, Esquiva };
private enum class ActoDuelo { Pildora, Combate, Transformacion, Derrota, Victoria, Celebracion, TresMeses, Epilogo, Perspectivas, Creditos };

ref class MuroDuelo {
public:
    Bitmap^ imagen;
    Point origen;
    float frente;
};

ref class VozGrabada { public: array<Byte>^ pcm; float duracion; };

ref class GifDuelo {
    Image^ imagen;
    Bitmap^ origen;
    Bitmap^ ampliada;
    Graphics^ dibujo;
    array<float>^ fines;
    int anterior=-1;
    float duracion;
public:
    explicit GifDuelo(String^ ruta) {
        imagen=Image::FromFile(ruta);
        int total=imagen->GetFrameCount(FrameDimension::Time);
        fines=gcnew array<float>(total);
        auto demoras=imagen->GetPropertyItem(0x5100)->Value;
        for(int i=0;i<total;++i) {
            int cs=demoras->Length>=(i+1)*4?BitConverter::ToInt32(demoras,i*4):8;
            duracion+=Math::Max(1,cs)*0.01f;
            fines[i]=duracion;
        }
        origen=gcnew Bitmap(imagen->Width,imagen->Height,PixelFormat::Format32bppPArgb);
        dibujo=Graphics::FromImage(origen);dibujo->CompositingMode=CompositingMode::SourceCopy;
        ampliada=gcnew Bitmap(origen->Width*2,origen->Height*2,PixelFormat::Format32bppPArgb);
    }
    ~GifDuelo() {delete dibujo;delete origen;delete ampliada;delete imagen;}
    property float Duracion {float get(){return duracion;}}
    void Pintar(Graphics^ g,float reloj,bool repetir) {
        float tiempo=repetir?std::fmod(reloj,duracion):reloj;
        int cuadro=Array::BinarySearch(fines,tiempo);
        if(cuadro<0)cuadro=~cuadro;
        cuadro=Math::Min(fines->Length-1,cuadro);
        if(cuadro!=anterior) {
            imagen->SelectActiveFrame(FrameDimension::Time,cuadro);
            dibujo->DrawImageUnscaled(imagen,0,0);
            int w=origen->Width,h=origen->Height;
            auto src=origen->LockBits(Drawing::Rectangle(0,0,w,h),ImageLockMode::ReadOnly,PixelFormat::Format32bppPArgb);
            try {
                auto dst=ampliada->LockBits(Drawing::Rectangle(0,0,w*2,h*2),ImageLockMode::WriteOnly,PixelFormat::Format32bppPArgb);
                try {
                    AmpliarCuadro(static_cast<unsigned char*>(src->Scan0.ToPointer()),src->Stride,
                        static_cast<unsigned char*>(dst->Scan0.ToPointer()),dst->Stride,w,h);
                } finally {ampliada->UnlockBits(dst);}
            } finally {origen->UnlockBits(src);}
            anterior=cuadro;
        }
        g->DrawImageUnscaled(ampliada,0,0);
    }
};


ref class DueloSigilo {
    literal float RadioBola=12.0f;
    literal float DuracionMutacion=4.5f;
    literal int CuadrosCaida=24;
    literal float DistanciaCarga=156.0f;
    literal float TiempoRecarga=5.0f;
    SigiloGeo::Mapa* geometria;
    SigiloGeo::Navegacion* navegacion;
    SigiloGeo::Navegacion* navegacionMonstruo;
    List<MuroDuelo^>^ muros=gcnew List<MuroDuelo^>();
    List<RectangleF>^ barro=gcnew List<RectangleF>();
    List<PointF>^ refugios=gcnew List<PointF>();
    List<PointF>^ ruta=gcnew List<PointF>();
    List<PointF>^ patrulla=gcnew List<PointF>();
    LluviaDuelo* lluvia;
    CanalDoblaje* canalVoz;
    bool lluviaIntentada;
    Bitmap^ campo;
    Bitmap^ cuervoReflexion;
    Bitmap^ granjaEpilogo;
    Bitmap^ pildora;
    Bitmap^ caidaBola;
    Bitmap^ fondoMutacion;
    GifDuelo^ gifLibertad;
    GifDuelo^ gifEpilogo;
    array<Bitmap^>^ spritesMutacion;
    array<Bitmap^>^ posesCaida;
    VozGrabada^ rugidoCambio;
    VozGrabada^ vozLibertad;
    VozGrabada^ vozReflexion;
    int vozPendiente=-1;
    float demoraVoz,restoVoz,proximaLinea;
    String^ textoPendiente;
    array<Bitmap^>^ monstruo;
    array<Bitmap^>^ posesMonstruo;
    array<Bitmap^>^ posesNapoleon;
    array<Bitmap^>^ bola;
    array<Bitmap^>^ napoleon;
    SoundPlayer^ disparo;
    array<VozGrabada^>^ voces=gcnew array<VozGrabada^>(4);
    array<VozGrabada^>^ cierre=gcnew array<VozGrabada^>(5);
    array<VozGrabada^>^ victoria=gcnew array<VozGrabada^>(2);
    VozGrabada^ vozPildora;
    array<PointF>^ trazos=gcnew array<PointF>(11);
    Pen^ linea=gcnew Pen(Color::White);
    SolidBrush^ pincel=gcnew SolidBrush(Color::White);
    Drawing::Font^ titulo=gcnew Drawing::Font("Segoe UI Semibold",26);
    Drawing::Font^ texto=gcnew Drawing::Font("Segoe UI",16);
    Drawing::Font^ detalle=gcnew Drawing::Font("Segoe UI",12);
    String^ frase="";
    PointF inicioBola,inicioNapoleon,jugador,jefe,camara,frente,carga,origenTiro,direccionTiro,destinoIA,ultimoVisto,inicioCaida,finCaida;
    ActoDuelo acto;
    PlanNapoleon plan;
    int siguientePatrulla,direccionJefe;
    float memoria;
    int vida,vidaJefe,balas,indiceRuta,tiros,recargas,indiceCierre;
    float reloj,tiempo,reposo,preparacion,impulso,proximoTiro,recarga,avisoTiro,impacto,invulnerable;
    float decision,subtitulo,animBola,animJefe,destello,esquiva;
    bool fuerte,anda,jefeAnda,jefeCorre,metaValida,apuntaDerecha;

    static SigiloGeo::Punto Native(PointF p) {return {p.X,p.Y};}
    static PointF Mano(SigiloGeo::Punto p) {return PointF(p.x,p.y);}
    static PointF Suma(PointF p,PointF v,float n) {return PointF(p.X+v.X*n,p.Y+v.Y*n);}
    static float D(PointF a,PointF b) {return std::sqrt(SigiloGeo::Dist2(Native(a),Native(b)));}
    static PointF Unidad(PointF a,PointF b) {
        float d=D(a,b);
        return d<0.001f?PointF(1,0):PointF((b.X-a.X)/d,(b.Y-a.Y)/d);
    }
    static int Direccion(PointF v) {
        if(std::abs(v.X)>std::abs(v.Y))return v.X<0?2:3;
        return v.Y<0?1:0;
    }
    static PointF PuntoJson(Object^ o) {
        auto a=safe_cast<System::Collections::IList^>(o);
        return PointF(Convert::ToSingle(a[0]),Convert::ToSingle(a[1]));
    }
    static std::vector<SigiloGeo::Punto> Poligono(Object^ o) {
        std::vector<SigiloGeo::Punto> p;
        for each(Object^ v in safe_cast<System::Collections::IList^>(o))p.push_back(Native(PuntoJson(v)));
        if(p.size()<3)throw gcnew InvalidDataException("Polígono incompleto en el campo del duelo.");
        return p;
    }
    static Bitmap^ Imagen(String^ path,int w,int h) {
        Image^ fuente=Image::FromFile(path);
        if(w==0){w=fuente->Width;h=fuente->Height;}
        Bitmap^ b=gcnew Bitmap(w,h,PixelFormat::Format32bppPArgb);
        Graphics^ g=Graphics::FromImage(b);
        g->CompositingMode=CompositingMode::SourceCopy;
        g->InterpolationMode=InterpolationMode::HighQualityBilinear;
        g->DrawImage(fuente,Drawing::Rectangle(0,0,w,h));
        delete g;delete fuente;
        return b;
    }
    MuroDuelo^ RecortarMuro(const std::vector<SigiloGeo::Punto>& vertices,float frenteY) {
        SigiloGeo::Poligono forma(vertices);
        auto m=gcnew MuroDuelo();
        m->origen=Point(static_cast<int>(2*forma.x0),static_cast<int>(2*forma.y0));
        m->frente=frenteY;
        int w=static_cast<int>(2*(forma.x1-forma.x0)),h=static_cast<int>(2*(forma.y1-forma.y0));
        m->imagen=gcnew Bitmap(w,h,PixelFormat::Format32bppPArgb);
        auto pts=gcnew array<PointF>(static_cast<int>(vertices.size()));
        for(int i=0;i<pts->Length;++i)pts[i]=PointF(2*vertices[i].x-m->origen.X,2*vertices[i].y-m->origen.Y);
        GraphicsPath^ path=gcnew GraphicsPath();
        path->AddPolygon(pts);
        Graphics^ g=Graphics::FromImage(m->imagen);
        g->SetClip(path);g->DrawImageUnscaled(campo,-m->origen.X,-m->origen.Y);
        delete g;delete path;
        return m;
    }
    static VozGrabada^ AudioOpcional(String^ path) {
        if(!File::Exists(path))return nullptr;
        auto bytes=File::ReadAllBytes(path);
        const int riff=0x46464952,wave=0x45564157,fmt=0x20746d66,data=0x61746164;
        if(bytes->Length>=12 && BitConverter::ToInt32(bytes,0)==riff && BitConverter::ToInt32(bytes,8)==wave) {
            bool pcmValido=false;
            for(int i=12;i<=bytes->Length-8;) {
                int id=BitConverter::ToInt32(bytes,i),n=BitConverter::ToInt32(bytes,i+4);
                i+=8;
                if(n<0 || n>bytes->Length-i)break;
                if(id==fmt && n>=16)pcmValido=BitConverter::ToUInt16(bytes,i)==1 &&
                    BitConverter::ToUInt16(bytes,i+2)==1 && BitConverter::ToInt32(bytes,i+4)==44100 &&
                    BitConverter::ToUInt16(bytes,i+14)==16;
                if(id==data && pcmValido && n>0 && n%2==0) {
                    auto clip=gcnew VozGrabada();
                    clip->pcm=gcnew array<Byte>(n);
                    Array::Copy(bytes,i,clip->pcm,0,n);clip->duracion=n/88200.0f;
                    return clip;
                }
                i+=n+(n&1);
            }
        }
        throw gcnew InvalidDataException("El doblaje debe estar en WAV PCM mono de 44,1 kHz: "+path);
    }
    void ReproducirVoz(VozGrabada^ clip) {
        if(clip==nullptr)return;
        pin_ptr<Byte> inicio=&clip->pcm[0];
        canalVoz->Reproducir(inicio,clip->pcm->Length);
    }
    static float TiempoLinea(VozGrabada^ clip,float minimo) {
        return clip==nullptr?minimo:Math::Max(minimo,clip->duracion+0.55f);
    }

    float RadioJefe() {return fuerte?22.0f:15.0f;}
    int Capacidad() {return fuerte?5:2;}
    float Alcance() {return fuerte?332.0f:278.0f;}
    int Perdigones() {return fuerte?11:7;}
    float Apertura() {return fuerte?0.25f:0.21f;}
    PointF OrigenVisual(PointF p) {return PointF(p.X*2-std::round(camara.X*2),p.Y*2-std::round(camara.Y*2));}
    bool Paso(PointF a,PointF b,float r) {return geometria->Paso(Native(a),Native(b),r);}
    bool Ver(PointF a,PointF b) {return geometria->Rayo(Native(a),Native(b),false)>=0.99999f;}
    PointF LimiteRayo(PointF a,PointF b) {return Suma(a,PointF(b.X-a.X,b.Y-a.Y),geometria->Rayo(Native(a),Native(b),true));}
    void SeguirCamara(float factor) {
        PointF centro=acto==ActoDuelo::Victoria || acto==ActoDuelo::Derrota?PointF((jugador.X+jefe.X)/2,(jugador.Y+jefe.Y)/2):jugador;
        float x=SigiloGeo::Acotar(centro.X-320,0,1032);
        float y=SigiloGeo::Acotar(centro.Y-180,0,581);
        camara=PointF(camara.X+(x-camara.X)*factor,camara.Y+(y-camara.Y)*factor);
    }
    void CambiarActo(ActoDuelo nuevo) {
        acto=nuevo;reloj=0;canalVoz->Detener();indiceCierre=-1;
        if(nuevo==ActoDuelo::Epilogo)proximaLinea=0.8f;
        if(nuevo==ActoDuelo::Celebracion)lluvia->Detener();
        if(nuevo==ActoDuelo::Victoria){
            proximaLinea=1.12f;avisoTiro=impacto=destello=0;
            inicioCaida=finCaida=jefe;
            frente=Unidad(jugador,jefe);
            PointF retroceso=Suma(jefe,frente,22);
            if(Paso(jefe,retroceso,RadioJefe()))finCaida=retroceso;
        }
        if(nuevo==ActoDuelo::Derrota){metaValida=false;avisoTiro=0;impulso=preparacion=0;}
        if(nuevo==ActoDuelo::Transformacion)ReproducirVoz(rugidoCambio);
        if(nuevo!=ActoDuelo::Combate){vozPendiente=-1;restoVoz=0;}
    }
    void Hablar(int id,String^ lineaTexto) {
        if(voces[id]==nullptr) {
            frase=lineaTexto;subtitulo=3.3f;
            return;
        }
        textoPendiente=lineaTexto;vozPendiente=id;
        demoraVoz=Math::Max(0.28f,restoVoz);
    }
    void IrA(PointF destino) {
        ruta->Clear();
        auto nav=fuerte?navegacionMonstruo:navegacion;
        for(auto p:nav->Camino(Native(jefe),Native(destino)))ruta->Add(Mano(p));
        indiceRuta=0;destinoIA=destino;metaValida=true;
    }
    PointF BuscarCobertura() {
        PointF mejor=jefe;float costo=100000;
        for each(PointF p in refugios) {
            if(D(p,jefe)>218 || Ver(p,jugador))continue;
            float c=D(p,jefe)+0.3f*std::abs(D(p,jugador)-140.0f);
            if(c<costo){costo=c;mejor=p;}
        }
        if(costo==100000) {
            PointF atras=Suma(jefe,Unidad(jugador,jefe),100);
            if(geometria->Libre(Native(atras),RadioJefe()))mejor=atras;
        }
        return mejor;
    }
    PointF ElegirFlanco(bool evitarCarga) {
        PointF mejor=jugador;
        float costo=100000;
        // Revisa ambos flancos. En la segunda fase favorece una posición
        // que quede fuera de la línea que Bola de Nieve ya fijó.
        PointF eje=Unidad(jugador,jefe);
        for(int lado=-1;lado<=1;lado+=2) {
            PointF lateral(-eje.Y*lado,eje.X*lado);
            PointF candidato=Suma(jefe,lateral,evitarCarga?57.0f:102.0f);
            if(!geometria->Libre(Native(candidato),RadioJefe()))continue;
            if(!Paso(jefe,candidato,RadioJefe()) && evitarCarga)continue;
            float c=D(candidato,jugador)+(Ver(candidato,jugador)?0:140);
            if(evitarCarga)c-=std::abs(SigiloGeo::Cruz(Native(candidato)-Native(jugador),Native(carga)))*2;
            if(c<costo){costo=c;mejor=candidato;}
        }
        if(evitarCarga && costo==100000)return jefe;
        return mejor;
    }
    void MoverJefe(float dt,float velocidad) {
        jefeAnda=jefeCorre=false;
        if(indiceRuta>=ruta->Count)return;
        PointF meta=ruta[indiceRuta];
        float dist=D(jefe,meta);
        if(dist<1.5f){++indiceRuta;return;}
        PointF rumbo=Unidad(jefe,meta);
        PointF dest=Suma(jefe,rumbo,Math::Min(velocidad*dt,dist));
        if(!Paso(jefe,dest,RadioJefe())){metaValida=false;return;}
        if(D(dest,jugador)<RadioBola+RadioJefe() && D(dest,jugador)<D(jefe,jugador))return;
        if(std::abs(rumbo.X)>0.12f)apuntaDerecha=rumbo.X>0;
        direccionJefe=Direccion(rumbo);
        jefe=dest;jefeAnda=true;jefeCorre=velocidad>=107.0f;
        animJefe=std::fmod(animJefe+dt*(jefeCorre?15.0f:9.0f),16.0f);
    }
    void Patrullar(float dt) {
        if(plan!=PlanNapoleon::Patrulla || !metaValida || indiceRuta>=ruta->Count) {
            if(plan==PlanNapoleon::Patrulla && metaValida) {
                siguientePatrulla=(siguientePatrulla+1)%patrulla->Count;
            } else {
                siguientePatrulla=0;
                for(int i=1;i<patrulla->Count;++i) {
                    if(D(jefe,patrulla[i])<D(jefe,patrulla[siguientePatrulla]))siguientePatrulla=i;
                }
            }
            plan=PlanNapoleon::Patrulla;IrA(patrulla[siguientePatrulla]);
        }
        MoverJefe(dt,fuerte?96.0f:79.0f);
    }
    void AcercarseTrasDerrota(float dt) {
        jefeAnda=jefeCorre=false;
        if(reloj<0.42f || D(jefe,jugador)<68.0f && Ver(jefe,jugador))return;
        if(!metaValida)IrA(jugador);
        MoverJefe(dt,82.0f);
    }
    void PrepararTiro() {
        avisoTiro=fuerte?0.64f:0.86f;
        PointF destino=jugador;
        if(fuerte && anda)destino=Suma(destino,frente,14);
        direccionTiro=Unidad(jefe,destino);apuntaDerecha=direccionTiro.X>=0;
        direccionJefe=Direccion(direccionTiro);
    }

    void Tirar() {
        avisoTiro=0;--balas;++tiros;origenTiro=jefe;impacto=0.40f;
        float centro=std::atan2(direccionTiro.Y,direccionTiro.X);
        int n=Perdigones();
        bool herido=false;
        for(int i=0;i<n;++i) {
            float a=centro-Apertura()+2*Apertura()*i/(n-1);
            PointF extremo=Suma(jefe,PointF(std::cos(a),std::sin(a)),Alcance());
            trazos[i]=LimiteRayo(jefe,extremo);
            if(SigiloGeo::DistanciaSegmento2(Native(jugador),Native(jefe),Native(trazos[i]))<RadioBola*RadioBola &&
                Ver(jefe,jugador))herido=true;
        }
        disparo->Play();
        if(herido && invulnerable<=0) {
            --vida;invulnerable=1.05f;destello=0.24f;
            if(vida==0){CambiarActo(ActoDuelo::Derrota);return;}
        }
        if(balas==0) {
            recarga=TiempoRecarga;metaValida=false;
            if((recargas++%2)==0)Hablar(0,"Napoleón: Odio recargar.");
            else Hablar(1,"Napoleón: Espera un poquito… ando recargando.");
        } else {
            proximoTiro=fuerte?0.70f:0.85f;
            if(tiros%5==1)Hablar(fuerte?3:2,fuerte?
                "Napoleón: La lluvia arrastrará tu sangre hasta el establo.":
                "Napoleón: Esta vez morirás, Bola de Nieve.");
        }
    }
    void ActualizarJefe(float dt) {
        float distancia=D(jefe,jugador);
        jefeAnda=jefeCorre=false;decision-=dt;
        bool visible=distancia<Alcance()+175.0f && Ver(jefe,jugador);
        if(visible){ultimoVisto=jugador;memoria=fuerte?4.0f:3.3f;}
        else memoria=Math::Max(0.0f,memoria-dt);

        // El cuerpo termina el retroceso antes de correr hacia la cobertura.
        if(recarga>0) {
            recarga-=dt;
            if(recarga<=0){balas=Capacidad();proximoTiro=0.27f;metaValida=false;plan=PlanNapoleon::Ninguno;}
            else if(impacto<=0.15f) {
                if(plan!=PlanNapoleon::Recarga || !metaValida) {
                    plan=PlanNapoleon::Recarga;
                    PointF refugio=BuscarCobertura();
                    IrA(refugio);
                }
                MoverJefe(dt,fuerte?84.0f:69.0f);
            }
            return;
        }
        if(impacto>0.15f)return;
        if(avisoTiro>0) {
            avisoTiro-=dt;
            if(avisoTiro<=0){avisoTiro=0;Tirar();}
            return;
        }
        proximoTiro-=dt;
        if(fuerte && esquiva<=0 && preparacion>0 && distancia<153 && distancia>40 &&
           std::abs(SigiloGeo::Cruz(Native(jefe)-Native(jugador),Native(carga)))<31 && visible) {
            plan=PlanNapoleon::Esquiva;IrA(ElegirFlanco(true));esquiva=4.1f;
        }
        if(plan==PlanNapoleon::Esquiva && esquiva>3.72f){MoverJefe(dt,136.0f);return;}

        if(visible) {
            if(distancia<Alcance()*0.93f && proximoTiro<=0){PrepararTiro();return;}
            if(distancia<Alcance()*0.93f && distancia>70 && proximoTiro<0.25f)return;
            if(plan!=PlanNapoleon::Combate || !metaValida || decision<=0) {
                plan=PlanNapoleon::Combate;
                PointF nuevo=jugador;
                if(distancia<Alcance()*0.78f && distancia>80) {
                    PointF lateral=ElegirFlanco(false);
                    if(D(lateral,jefe)>20 && D(lateral,jugador)<Alcance())nuevo=lateral;
                } else if(distancia<=70) {
                    PointF atras=Suma(jefe,Unidad(jugador,jefe),94);
                    if(geometria->Libre(Native(atras),RadioJefe()))nuevo=atras;
                }
                IrA(nuevo);decision=fuerte?0.57f:0.74f;
            }
            bool corre=distancia>Alcance()*0.67f;
            MoverJefe(dt,corre?(fuerte?123.0f:112.0f):(fuerte?88.0f:77.0f));
            return;
        }
        if(memoria>0 && D(jefe,ultimoVisto)>28) {
            if(plan!=PlanNapoleon::Busca || !metaValida || D(destinoIA,ultimoVisto)>32) {
                plan=PlanNapoleon::Busca;IrA(ultimoVisto);
            }
            MoverJefe(dt,fuerte?123.0f:112.0f);
            return;
        }
        Patrullar(dt);
    }

    void TerminarTransformacion() {
        fuerte=true;balas=Capacidad();avisoTiro=recarga=subtitulo=impacto=destello=0;plan=PlanNapoleon::Ninguno;
        if(!geometria->Libre(Native(jefe),RadioJefe())) {
            for(int r=6;r<=42 && !geometria->Libre(Native(jefe),RadioJefe());r+=6)
                for(int n=0;n<8;++n) {
                    float a=n*0.78539816f;
                    PointF p=Suma(jefe,PointF(std::cos(a),std::sin(a)),static_cast<float>(r));
                    if(geometria->Libre(Native(p),RadioJefe())){jefe=p;break;}
                }
        }
        metaValida=false;proximoTiro=1.35f;CambiarActo(ActoDuelo::Combate);
    }
    void GolpearJefe() {
        --vidaJefe;impulso=0;reposo=0.48f;destello=0.19f;
        if(vidaJefe==2 && !fuerte){CambiarActo(ActoDuelo::Transformacion);return;}
        if(vidaJefe==0){CambiarActo(ActoDuelo::Victoria);return;}
        // El impacto interrumpe la puntería, incluso con cartuchos restantes.
        avisoTiro=0;proximoTiro=Math::Max(proximoTiro,0.83f);
        if(recarga<=0) {
            PointF desplazamiento=Suma(jefe,carga,24);
            if(Paso(jefe,desplazamiento,RadioJefe()))jefe=desplazamiento;
        }
        metaValida=false;
    }
    void AvanzarCarga(float dt) {
        float restante=Math::Min(impulso,354.0f*dt);
        while(restante>0.001f && impulso>0.001f) {
            float tramo=Math::Min(restante,3.0f);
            PointF fin=Suma(jugador,carga,tramo);
            if(!Paso(jugador,fin,RadioBola)){impulso=0;break;}
            if(D(fin,jefe)<=RadioBola+RadioJefe()+5 && Ver(fin,jefe)){GolpearJefe();return;}
            jugador=fin;restante-=tramo;impulso-=tramo;anda=true;
        }
        animBola+=dt*22;
        if(impulso<=0.001f){impulso=0;reposo=0.46f;}
    }
    void Andar(float dt,float dx,float dy) {
        anda=false;
        if(preparacion>0) {
            preparacion-=dt;
            if(preparacion<=0){preparacion=0;impulso=DistanciaCarga;}
            return;
        }
        if(impulso>0){AvanzarCarga(dt);return;}
        if(dx==0 && dy==0)return;
        frente=Unidad(PointF(0,0),PointF(dx,dy));
        float velocidad=127.0f;
        for each(RectangleF zona in barro) {
            float nx=(jugador.X-zona.X)/zona.Width,ny=(jugador.Y-zona.Y)/zona.Height;
            if(nx*nx+ny*ny<1){velocidad=98;break;}
        }
        PointF dest=Suma(jugador,frente,velocidad*dt);
        if(Mover(dest) || Mover(PointF(dest.X,jugador.Y)) || Mover(PointF(jugador.X,dest.Y))) {
            anda=true;animBola+=dt*12;
        }
    }
    bool Mover(PointF dest) {
        if(D(dest,jugador)<0.001f || !Paso(jugador,dest,RadioBola))return false;
        if(D(dest,jefe)<RadioBola+RadioJefe() && D(dest,jefe)<D(jugador,jefe))return false;
        jugador=dest;return true;
    }
    void Rect(Graphics^ g,int x,int y,int w,int h,Color color) {
        pincel->Color=color;g->FillRectangle(pincel,x,y,w,h);
    }
    void Escribir(Graphics^ g,String^ s,Drawing::Font^ f,Color color,float x,float y) {
        pincel->Color=color;g->DrawString(s,f,pincel,x,y);
    }
    void Sub(Graphics^ g,String^ s) {
        Rect(g,100,607,1080,83,Color::FromArgb(213,7,12,16));
        pincel->Color=Color::White;
        StringFormat^ forma=gcnew StringFormat();
        forma->Alignment=StringAlignment::Center;forma->LineAlignment=StringAlignment::Center;
        g->DrawString(s,texto,pincel,RectangleF(135,611,1010,72),forma);
        delete forma;
    }
    static void Sprite(Graphics^ g,array<Bitmap^>^ hojas,PointF p,int dir,bool mueve,float fase) {
        Bitmap^ b=hojas[dir*16+(mueve?static_cast<int>(fase)%16:0)];
        g->DrawImageUnscaled(b,static_cast<int>(p.X-b->Width/2),static_cast<int>(p.Y-b->Height*235.0f/256.0f));
    }
    void Sombra(Graphics^ g,PointF p,float ancho) {
        pincel->Color=Color::FromArgb(90,9,13,16);
        g->FillEllipse(pincel,p.X-ancho*0.53f,p.Y-8.0f,ancho*1.06f,14.0f);
        pincel->Color=Color::FromArgb(85,6,11,15);
        g->FillEllipse(pincel,p.X-ancho*0.40f,p.Y-5.0f,ancho*0.80f,9.0f);
    }
    static array<Bitmap^>^ CargarPoses(String^ path,int columnas,int filas,bool duplicar) {
        Bitmap^ atlas=Imagen(path,0,0);
        int total=columnas*filas,w=atlas->Width/columnas,h=atlas->Height/filas;
        auto poses=gcnew array<Bitmap^>(duplicar?total*2:total);
        for(int i=0;i<total;++i) {
            poses[i]=atlas->Clone(Drawing::Rectangle(i%columnas*w,i/columnas*h,w,h),PixelFormat::Format32bppPArgb);
            if(duplicar) {
                poses[i+total]=safe_cast<Bitmap^>(poses[i]->Clone());
                poses[i+total]->RotateFlip(RotateFlipType::RotateNoneFlipX);
            }
        }
        delete atlas;
        return poses;
    }
    static void Pose(Graphics^ g,Bitmap^ frame,PointF p,float retroceso) {
        g->DrawImageUnscaled(frame,static_cast<int>(p.X-frame->Width/2.0f+retroceso),
                            static_cast<int>(p.Y-frame->Height+4));
    }
    void Fogonazo(Graphics^ g,PointF p) {
        float t=0.40f-impacto;
        float magnitud=fuerte?1.26f:1.0f;
        float lado=apuntaDerecha?1.0f:-1.0f;
        PointF boca(p.X+lado*(fuerte?97.0f:56.0f),p.Y-(fuerte?164.0f:111.0f));
        if(t<0.105f) {
            float a=1-t/0.105f;
            pincel->Color=Color::FromArgb(static_cast<int>(a*80),255,148,55);
            g->FillEllipse(pincel,boca.X-31*magnitud,boca.Y-26*magnitud,62.0f*magnitud,52.0f*magnitud);
            array<PointF>^ forma=gcnew array<PointF>{
                PointF(boca.X-lado*9,boca.Y),PointF(boca.X+lado*7,boca.Y-8),
                PointF(boca.X+lado*20*magnitud,boca.Y-16),PointF(boca.X+lado*19,boca.Y-5),
                PointF(boca.X+lado*34*magnitud,boca.Y-2),PointF(boca.X+lado*18,boca.Y+6),
                PointF(boca.X+lado*16,boca.Y+13),PointF(boca.X+lado*4,boca.Y+5)};
            pincel->Color=Color::FromArgb(static_cast<int>(a*235),255,174,68);g->FillPolygon(pincel,forma);
            pincel->Color=Color::FromArgb(static_cast<int>(a*240),255,241,189);
            g->FillEllipse(pincel,boca.X-7,boca.Y-5,17.0f*magnitud,10.0f);
        }
        for(int i=0;i<9;++i) {
            float d=t*(34.0f+i*8.0f);
            float x=boca.X+lado*(d+2*i),y=boca.Y-t*(26+i*4)+std::sin(i*4.0f)*d*0.23f;
            float r=3+t*(15+i%4*6);
            pincel->Color=Color::FromArgb(static_cast<int>(impacto*125),148,152,155);
            g->FillEllipse(pincel,x-r,y-r,2*r,2*r);
        }
    }
    void ImpactosSuelo(Graphics^ g) {
        if(impacto<=0 || impacto>0.35f)return;
        float t=0.40f-impacto;
        for(int i=0;i<Perdigones();++i) {
            PointF fin=trazos[i];
            PointF p=OrigenVisual(fin);
            for(int k=0;k<4;++k) {
                float a=(i*3.91f+k*5.38f),r=(8.0f+k*8)*t;
                float x=p.X+std::cos(a)*r,y=p.Y+std::sin(a)*r-t*(20+k*13);
                float tam=1.0f+(k%3)*1.5f+t*3;
                pincel->Color=Color::FromArgb(static_cast<int>(impacto*(k==0?390:220)),
                    k==0?208:137,k==0?166:123,k==0?103:110);
                g->FillEllipse(pincel,x-tam,y-tam,2*tam,2*tam);
            }
        }
    }
    void PintarJefe(Graphics^ g) {
        PointF p=OrigenVisual(jefe);
        int lado=apuntaDerecha?0:1;
        auto s=monstruo[lado];
        Sombra(g,p,acto==ActoDuelo::Victoria && reloj>0.65f?132.0f:fuerte?63.0f:40.0f);
        if(acto==ActoDuelo::Victoria){
            int i=Math::Min(CuadrosCaida-1,static_cast<int>(reloj*23));
            Pose(g,posesCaida[i+lado*CuadrosCaida],p,0);
            return;
        }
        if(avisoTiro>0 || impacto>0) {
            int accion=avisoTiro>0?(avisoTiro>(fuerte?0.44f:0.61f)?0:1):impacto>0.260f?2:3;
            auto cel=fuerte?posesMonstruo[8+accion+lado*12]:posesNapoleon[accion+lado*4];
            float rebote=impacto>0.23f?(impacto-0.23f)*45*(apuntaDerecha?-1:1):0;
            Pose(g,cel,p,rebote);
            if(avisoTiro>0) {
                float altura=fuerte?199.0f:147.0f;
                float brillar=0.45f+0.45f*std::sin(avisoTiro*17.0f);
                pincel->Color=Color::FromArgb(static_cast<int>(100+brillar*120),255,154,98);
                g->FillEllipse(pincel,p.X-4.0f,p.Y-altura-7.0f,8.0f,8.0f);
            } else Fogonazo(g,OrigenVisual(origenTiro));
            return;
        }
        if(fuerte) {
            if(jefeAnda)Pose(g,posesMonstruo[(static_cast<int>(animJefe)%8)+lado*12],p,0);
            else g->DrawImageUnscaled(s,static_cast<int>(p.X-s->Width*(apuntaDerecha?0.38f:0.62f)),static_cast<int>(p.Y-s->Height));
            return;
        }
        if(jefeCorre) {
            auto estado=g->Save();
            g->TranslateTransform(p.X,p.Y);
            g->RotateTransform(apuntaDerecha?11.0f:-11.0f);
            Sprite(g,napoleon,PointF(0,0),direccionJefe,true,animJefe);
            g->Restore(estado);
        } else Sprite(g,napoleon,p,direccionJefe,jefeAnda,animJefe);
    }

    void Lluvia(Graphics^ g) {
        linea->Color=Color::FromArgb(66,165,194,217);linea->Width=1;
        for(int i=0;i<100;++i) {
            float x=std::fmod(i*163.11f+1310.0f-std::fmod(tiempo*(135.0f+i%5*16),1310.0f),1310.0f);
            float y=std::fmod(i*107.33f+tiempo*(380.0f+i%7*23),740.0f);
            g->DrawLine(linea,x,y,x-7.0f,y+18.0f+i%13);
        }
        float relampago=std::fmod(tiempo,16.7f);
        if(relampago>16.45f)Rect(g,0,0,1280,720,Color::FromArgb(static_cast<int>((16.7f-relampago)*150),162,196,237));
    }
    void PintarCampo(Graphics^ g,bool debug) {
        auto origen=Drawing::Rectangle(static_cast<int>(std::round(camara.X*2)),static_cast<int>(std::round(camara.Y*2)),1280,720);
        g->InterpolationMode=InterpolationMode::NearestNeighbor;g->CompositingMode=CompositingMode::SourceCopy;
        g->DrawImage(campo,Drawing::Rectangle(0,0,1280,720),origen,GraphicsUnit::Pixel);
        g->CompositingMode=CompositingMode::SourceOver;
        ImpactosSuelo(g);
        bool p=false,j=false;
        for each(MuroDuelo^ m in muros) {
            if(jugador.Y<m->frente && jefe.Y<m->frente) {
                if(jugador.Y<jefe.Y){if(!p)PintarBola(g);if(!j)PintarJefe(g);}
                else {if(!j)PintarJefe(g);if(!p)PintarBola(g);}
                p=j=true;
            } else {
                if(!p && jugador.Y<m->frente){PintarBola(g);p=true;}
                if(!j && jefe.Y<m->frente){PintarJefe(g);j=true;}
            }
            int x=m->origen.X-origen.X,y=m->origen.Y-origen.Y;
            if(x<1280 && y<720 && x+m->imagen->Width>0 && y+m->imagen->Height>0)
                g->DrawImageUnscaled(m->imagen,x,y);
        }
        if(!p && !j && jefe.Y<jugador.Y){PintarJefe(g);j=true;}
        if(!p)PintarBola(g);
        if(!j)PintarJefe(g);
        Lluvia(g);
        if(destello>0)Rect(g,0,0,1280,720,Color::FromArgb(static_cast<int>(destello*255),106,13,24));
        if(debug) {
            linea->Color=Color::Orange;linea->Width=2;
            for(const auto& m:geometria->solidos) {
                const auto& pts=m.poligono.puntos;
                for(size_t i=0,j=pts.size()-1;i<pts.size();j=i++)
                    g->DrawLine(linea,OrigenVisual(Mano(pts[j])),OrigenVisual(Mano(pts[i])));
            }
        }
    }
    void PintarBola(Graphics^ g) {
        PointF p=OrigenVisual(jugador);
        Sombra(g,p,52.0f);
        if(acto==ActoDuelo::Derrota) {
            RebelionGranja::dibujarCaida(g,caidaBola,p.X,p.Y,92.0f,frente.X>=0);
            return;
        }
        if(preparacion>0 || impulso>0) {
            pincel->Color=Color::FromArgb(135,235,190,108);
            g->FillEllipse(pincel,p.X-24,p.Y-8,48.0f,14.0f);
        }
        if(invulnerable<=0 || static_cast<int>(tiempo*15)%2==0 || acto!=ActoDuelo::Combate)
            Sprite(g,bola,p,Direccion(frente),anda,animBola);
    }
    void HUD(Graphics^ g) {
        Rect(g,28,24,323,94,Color::FromArgb(210,9,15,23));
        Escribir(g,"BOLA DE NIEVE",detalle,Color::White,42,32);
        Escribir(g,"Vida "+vida+"/"+VidasDeBola(),texto,Color::FromArgb(255,239,218,192),42,53);
        Escribir(g,preparacion>0?"Preparando embestida…":reposo>0?"Recuperando el aliento…":"Espacio  ·  Embestir",detalle,Color::Gainsboro,42,87);
        Rect(g,918,24,334,108,Color::FromArgb(210,9,15,23));
        Escribir(g,fuerte?"NAPOLEÓN  ·  TRANSFORMADO":"NAPOLEÓN",detalle,Color::White,932,33);
        for(int i=0;i<VidasDeNapoleon();++i)Rect(g,935+i*59,59,51,8,i<vidaJefe?Color::IndianRed:Color::FromArgb(255,55,61,66));
        String^ municion=recarga>0?"Recargando… "+Math::Ceiling(recarga)+" s":"Cartuchos  "+balas+" / "+Capacidad();
        Escribir(g,avisoTiro>0?"¡Apuntando!":municion,detalle,avisoTiro>0?Color::Salmon:Color::FromArgb(255,238,196,141),932,83);
        PointF p=OrigenVisual(jefe);
        if(p.X<-22||p.X>1302||p.Y<-22||p.Y>742) {
            float x=SigiloGeo::Acotar(p.X,50,1230),y=SigiloGeo::Acotar(p.Y,147,570);
            Escribir(g,"◆",detalle,Color::IndianRed,x,y);
        }
        if(subtitulo>0)Sub(g,frase);
    }
    String^ Parlamentos(int n) {
        switch(n) {
        case 0:return "Bola de Nieve: Cuervo, vuela a las granjas vecinas. Diles que aquí los animales nos liberamos de los humanos.";
        case 1:return "Diles que pueden hacer lo mismo si se cuidan unos a otros. Cuando tengan miedo, que recuerden que aquí también lo tuvimos.";
        case 2:return "Boxer habría querido ver esto. Hay pan para todos y todavía, al amanecer, me parece oír sus pasos.";
        case 3:return "Vuela, amigo. Que sepan que pueden ser libres. Y que cuando llegue el día, habrá un sitio para ellos a nuestra mesa.";
        default:return "Cuervo: Volaré antes de que anochezca. Y les contaré quién les abrió el camino.";
        }
    }

    static int VidasDeBola() {
        return RebelionGranja::ParametrosJuego::Valor(RebelionGranja::AjusteJuego::VidasDuelo);
    }
    static int VidasDeNapoleon() {
        return RebelionGranja::ParametrosJuego::Valor(RebelionGranja::AjusteJuego::VidasNapoleon);
    }
    void PintarPerspectivas(Graphics^ g) {
        g->DrawImageUnscaled(granjaEpilogo,0,0);
        Rect(g,0,0,1280,720,Color::FromArgb(198,13,17,20));
        Escribir(g,L"Tres miradas sobre la rebelión",titulo,Color::Ivory,150,139);
        Escribir(g,L"El Viejo Mayor nos mostró por qué los animales tenían miedo de hablar.",texto,Color::WhiteSmoke,155,245);
        Escribir(g,L"Con Boxer vivimos cuánto costó echar a Jones y sostener la granja entre todos.",texto,Color::WhiteSmoke,155,307);
        Escribir(g,L"Desde el exilio de Bola de Nieve vimos lo que sufrían quienes cuestionaban a los nuevos jefes.",texto,Color::WhiteSmoke,155,369);
        Escribir(g,L"Al reunir las tres miradas entendimos que la libertad también depende de quién puede alzar la voz.",texto,Color::Khaki,155,470);
        Escribir(g,L"Enter  ·  Continuar",detalle,Color::Gainsboro,155,584);
    }

public:
    DueloSigilo(String^ carpeta,array<Bitmap^>^ hojaBola,array<Bitmap^>^ hojaNapoleon,SoundPlayer^ efecto) {
        lluvia=new LluviaDuelo();canalVoz=new CanalDoblaje();
        bola=hojaBola;napoleon=hojaNapoleon;disparo=efecto;
        campo=Imagen(Path::Combine(carpeta,"campo.png"),3344,1882);
        cuervoReflexion=Imagen(Path::Combine(carpeta,"cuervo_reflexion.png"),1280,720);
        granjaEpilogo=Imagen(Path::Combine(carpeta,"epilogo.png"),1280,720);
        pildora=Imagen(Path::Combine(carpeta,"pildora.png"),1280,720);
        caidaBola=Imagen(Path::Combine(Application::StartupPath,"assets","caida_bola.png"),0,0);
        monstruo=gcnew array<Bitmap^>(2);
        monstruo[0]=Imagen(Path::Combine(carpeta,"napoleon_monstruo.png"),0,0);
        monstruo[1]=safe_cast<Bitmap^>(monstruo[0]->Clone());monstruo[1]->RotateFlip(RotateFlipType::RotateNoneFlipX);
        posesMonstruo=CargarPoses(Path::Combine(carpeta,"movimiento_monstruo.png"),4,3,true);
        posesNapoleon=CargarPoses(Path::Combine(carpeta,"acciones_napoleon.png"),4,1,true);
        spritesMutacion=CargarPoses(Path::Combine(carpeta,"sprites_metamorfosis.png"),8,8,false);
        posesCaida=CargarPoses(Path::Combine(carpeta,"caida_napoleon.png"),6,4,true);
        fondoMutacion=Imagen(Path::Combine(carpeta,"fondo_metamorfosis.png"),1280,720);
        gifLibertad=gcnew GifDuelo(Path::Combine(carpeta,"libertad.gif"));
        gifEpilogo=gcnew GifDuelo(Path::Combine(carpeta,"epilogo_animado.gif"));
        String^ raw=File::ReadAllText(Path::Combine(carpeta,"campo.json"));
        auto parser=gcnew JavaScriptSerializer();
        auto d=safe_cast<System::Collections::IDictionary^>(parser->DeserializeObject(raw));
        geometria=new SigiloGeo::Mapa(Poligono(d["limites"]));
        inicioBola=PuntoJson(d["jugador"]);inicioNapoleon=PuntoJson(d["napoleon"]);
        for each(Object^ p in safe_cast<System::Collections::IList^>(d["patrullaNapoleon"]))patrulla->Add(PuntoJson(p));
        if(patrulla->Count==0)throw gcnew InvalidDataException("Falta la patrulla de Napoleón.");
        for each(Object^ o in safe_cast<System::Collections::IList^>(d["muros"])) {
            auto m=safe_cast<System::Collections::IDictionary^>(o);
            auto pol=SigiloGeo::Poligono(Poligono(m["huella"]));
            for(float x : {pol.x0+50, (pol.x0+pol.x1)*0.5f, pol.x1-50}) {
                refugios->Add(PointF(x,pol.y0-45));refugios->Add(PointF(x,pol.y1+45));
            }
            geometria->solidos.push_back({std::move(pol),true,true});
            muros->Add(RecortarMuro(Poligono(m["mascara"]),Convert::ToSingle(m["frente"])));
        }
        for each(Object^ o in safe_cast<System::Collections::IList^>(d["barro"])) {
            auto a=safe_cast<System::Collections::IList^>(o);
            barro->Add(RectangleF(Convert::ToSingle(a[0]),Convert::ToSingle(a[1]),Convert::ToSingle(a[2]),Convert::ToSingle(a[3])));
        }
        navegacion=new SigiloGeo::Navegacion(*geometria,15,1672,941);
        navegacionMonstruo=new SigiloGeo::Navegacion(*geometria,22,1672,941);
        rugidoCambio=AudioOpcional(Path::Combine(carpeta,"rugido_transformacion.wav"));
        vozLibertad=AudioOpcional(Path::Combine(carpeta,"libertad_voz.wav"));
        vozReflexion=AudioOpcional(Path::Combine(carpeta,"boxer_reflexion.wav"));
        for(int i=0;i<4;++i){voces[i]=AudioOpcional(Path::Combine(carpeta,"napoleon_"+i+".wav"));cierre[i]=AudioOpcional(Path::Combine(carpeta,"epilogo_"+i+".wav"));}
        cierre[4]=AudioOpcional(Path::Combine(carpeta,"cuervo.wav"));
        vozPildora=AudioOpcional(Path::Combine(carpeta,"pildora_voz.wav"));
        for(int i=0;i<2;++i)victoria[i]=AudioOpcional(Path::Combine(carpeta,"victoria_"+i+".wav"));
        Inicio(true);
    }
    ~DueloSigilo() {
        delete canalVoz;delete lluvia;delete navegacion;delete navegacionMonstruo;delete geometria;
        delete campo;delete cuervoReflexion;delete granjaEpilogo;delete pildora;delete caidaBola;delete fondoMutacion;delete gifLibertad;delete gifEpilogo;
        for each(Bitmap^ b in spritesMutacion)delete b;
        for each(Bitmap^ b in posesCaida)delete b;
        for each(Bitmap^ b in monstruo)delete b;
        for each(Bitmap^ b in posesMonstruo)delete b;
        for each(Bitmap^ b in posesNapoleon)delete b;
        for each(MuroDuelo^ m in muros)delete m->imagen;
        delete linea;delete pincel;delete titulo;delete texto;delete detalle;
    }
    void Inicio(bool prologo) {
        lluvia->Detener();lluviaIntentada=false;
        jugador=inicioBola;jefe=inicioNapoleon;frente=PointF(1,0);carga=frente;
        vida=VidasDeBola();vidaJefe=VidasDeNapoleon();fuerte=false;balas=Capacidad();tiros=recargas=0;
        preparacion=impulso=reposo=recarga=avisoTiro=impacto=invulnerable=animBola=animJefe=decision=subtitulo=destello=esquiva=0;
        tiempo=memoria=restoVoz=0;proximoTiro=1.8f;anda=jefeAnda=jefeCorre=metaValida=apuntaDerecha=false;frase="";
        plan=PlanNapoleon::Ninguno;siguientePatrulla=0;direccionJefe=2;
        ruta->Clear();indiceRuta=0;vozPendiente=-1;
        CambiarActo(prologo?ActoDuelo::Pildora:ActoDuelo::Combate);SeguirCamara(1);
    }
    void MostrarCreditos() {CambiarActo(ActoDuelo::Creditos);}
    bool MusicaDeCombate() {return acto==ActoDuelo::Combate || acto==ActoDuelo::Transformacion;}
    bool Completado() {return acto==ActoDuelo::Creditos;}
    bool Derrotado() {return acto==ActoDuelo::Derrota;}
    void Pausar(bool pausa) {lluvia->Pausa(pausa);canalVoz->Pausa(pausa);}
    bool Pausable() {return acto==ActoDuelo::Combate;}
    void SiguienteCinematica() {
        Pausar(false);
        if(acto==ActoDuelo::Pildora || acto==ActoDuelo::Combate || acto==ActoDuelo::Derrota) {
            if(vida==0)vida=VidasDeBola();
            if(!fuerte) {
                vidaJefe=2;avisoTiro=impacto=destello=0;
                CambiarActo(ActoDuelo::Transformacion);
                return;
            }
            // Acerca el encuadre de la caída si la cinemática se pide a mitad
            // del campo, lejos de Napoleón.
            if(D(jugador,jefe)>110) {
                for(int i=0;i<8;++i) {
                    float angulo=i*0.78539816f;
                    PointF p=Suma(jugador,PointF(std::cos(angulo),std::sin(angulo)),49);
                    if(Paso(jugador,p,RadioJefe())){jefe=p;apuntaDerecha=jefe.X>=jugador.X;break;}
                }
            }
            vidaJefe=0;CambiarActo(ActoDuelo::Victoria);
        } else if(acto==ActoDuelo::Transformacion) {
            fuerte=true;acto=ActoDuelo::Combate;
            SiguienteCinematica();
        } else if(acto==ActoDuelo::Victoria)CambiarActo(ActoDuelo::Celebracion);
        else if(acto==ActoDuelo::Celebracion)CambiarActo(ActoDuelo::TresMeses);
        else if(acto==ActoDuelo::TresMeses)CambiarActo(ActoDuelo::Epilogo);
        else if(acto==ActoDuelo::Epilogo)CambiarActo(ActoDuelo::Perspectivas);
        else if(acto==ActoDuelo::Perspectivas)CambiarActo(ActoDuelo::Creditos);
    }

    void Enter() {
        switch(acto) {
            case ActoDuelo::Pildora: CambiarActo(ActoDuelo::Combate);break;
            case ActoDuelo::Transformacion: TerminarTransformacion();break;
            case ActoDuelo::Victoria: CambiarActo(ActoDuelo::Celebracion);break;
            case ActoDuelo::Celebracion: CambiarActo(ActoDuelo::TresMeses);break;
            case ActoDuelo::TresMeses: CambiarActo(ActoDuelo::Epilogo);break;
            case ActoDuelo::Epilogo: CambiarActo(ActoDuelo::Perspectivas);break;
            case ActoDuelo::Perspectivas: CambiarActo(ActoDuelo::Creditos);break;
            case ActoDuelo::Derrota: Inicio(false);break;
            default: break;
        }
    }
    bool ReintentarDerrota() {
        if(acto!=ActoDuelo::Derrota)return false;
        Inicio(false);return true;
    }
    void Embestir(float dx,float dy) {
        if(acto!=ActoDuelo::Combate || preparacion>0 || impulso>0 || reposo>0)return;
        if(dx!=0 || dy!=0)frente=Unidad(PointF(0,0),PointF(dx,dy));
        carga=frente;preparacion=0.31f;
    }
    void AvanzarDialogo(array<VozGrabada^>^ dialogo,float minimo,ActoDuelo siguiente) {
        if(reloj<proximaLinea)return;
        if(indiceCierre+1>=dialogo->Length){CambiarActo(siguiente);return;}
        auto clip=dialogo[++indiceCierre];
        ReproducirVoz(clip);
        proximaLinea=reloj+TiempoLinea(clip,minimo);
    }

    void Actualizar(float dt,float dx,float dy) {
        reloj+=dt;tiempo+=dt;
        if(acto==ActoDuelo::Creditos) {
            if(reloj>=0.45f && indiceCierre<0) {
                indiceCierre=0;
                ReproducirVoz(vozReflexion);
            }
            return;
        }
        if(!lluviaIntentada && acto<=ActoDuelo::Victoria){lluviaIntentada=true;lluvia->Iniciar();}
        if(acto==ActoDuelo::Combate) {
            restoVoz=Math::Max(0.0f,restoVoz-dt);
            if(vozPendiente>=0 && (demoraVoz-=dt)<=0) {
                auto clip=voces[vozPendiente];
                ReproducirVoz(clip);
                restoVoz=clip->duracion;
                frase=textoPendiente;subtitulo=TiempoLinea(clip,3.3f);
                vozPendiente=-1;
            }
            reposo=Math::Max(0.0f,reposo-dt);esquiva=Math::Max(0.0f,esquiva-dt);
            invulnerable=Math::Max(0.0f,invulnerable-dt);impacto=Math::Max(0.0f,impacto-dt);
            subtitulo=Math::Max(0.0f,subtitulo-dt);destello=Math::Max(0.0f,destello-dt);
            Andar(dt,dx,dy);
            if(acto==ActoDuelo::Combate)ActualizarJefe(dt);
            SeguirCamara(Math::Min(1.0f,dt*8));
        } else if(acto==ActoDuelo::Pildora) {
            if(reloj>=0.9f && indiceCierre<0){indiceCierre=0;ReproducirVoz(vozPildora);}
            if(reloj>=Math::Max(6.6f,0.9f+TiempoLinea(vozPildora,0)))CambiarActo(ActoDuelo::Combate);
        }
        else if(acto==ActoDuelo::Transformacion && reloj>=DuracionMutacion)TerminarTransformacion();
        else if(acto==ActoDuelo::Derrota) {
            impacto=Math::Max(0.0f,impacto-dt);destello=Math::Max(0.0f,destello-dt);
            AcercarseTrasDerrota(dt);SeguirCamara(Math::Min(1.0f,dt*4));
        } else if(acto==ActoDuelo::Victoria) {
            SeguirCamara(Math::Min(1.0f,dt*4));impacto=destello=avisoTiro=0;
            float caer=SigiloGeo::Acotar(reloj/0.96f,0,1);
            jefe=Suma(inicioCaida,PointF(finCaida.X-inicioCaida.X,finCaida.Y-inicioCaida.Y),caer*caer*(3-2*caer));
            AvanzarDialogo(victoria,3.4f,ActoDuelo::Celebracion);
        } else if(acto==ActoDuelo::Celebracion) {
            if(reloj>=1.0f && indiceCierre<0){indiceCierre=0;ReproducirVoz(vozLibertad);}
            if(reloj>=Math::Max(gifLibertad->Duracion,1.0f+TiempoLinea(vozLibertad,6.0f)))
                CambiarActo(ActoDuelo::TresMeses);
        } else if(acto==ActoDuelo::TresMeses) {
            if(reloj>=2.55f)CambiarActo(ActoDuelo::Epilogo);
        } else if(acto==ActoDuelo::Epilogo)
            AvanzarDialogo(cierre,6.6f,ActoDuelo::Perspectivas);
        else if(acto==ActoDuelo::Perspectivas && reloj>=21.0f)
            CambiarActo(ActoDuelo::Creditos);
    }

    void Pintar(Graphics^ g,bool debug,bool pausa) {
        if(acto==ActoDuelo::Pildora) {
            g->InterpolationMode=InterpolationMode::Bilinear;
            g->DrawImageUnscaled(pildora,0,0);
            Rect(g,0,0,1280,720,Color::FromArgb(static_cast<int>(Math::Max(0.0f,1.0f-reloj)*170+Math::Max(0.0f,reloj-5.6f)*180),5,9,16));
            Sub(g,reloj<3.0f?"Bola de Nieve se llevó la píldora a la boca. «Por ti, Boxer».":
                "Sintió un calor violento en el pecho. Se levantó. Afuera, Napoleón lo esperaba entre los muros.");
            return;
        }
        if(acto==ActoDuelo::Transformacion) {
            g->DrawImageUnscaled(fondoMutacion,0,0);
            int cuadro=Math::Min(63,static_cast<int>(reloj*64/DuracionMutacion));
            PointF pie(635,540);
            Sombra(g,pie,180.0f+cuadro*1.2f);
            Pose(g,spritesMutacion[cuadro],pie,0);
            Lluvia(g);
            float pulso1=(reloj-1.35f)*16,pulso2=(reloj-3.22f)*15;
            float relampago=std::exp(-pulso1*pulso1)+0.78f*std::exp(-pulso2*pulso2);
            if(relampago>0.016f)Rect(g,0,0,1280,720,Color::FromArgb(static_cast<int>(relampago*71),193,214,244));
            if(reloj>3.25f)Sub(g,"Napoleón soltó un rugido y se levantó entre la lluvia.");
            return;
        }
        if(acto==ActoDuelo::Celebracion) {
            gifLibertad->Pintar(g,reloj,false);
            if(reloj<0.78f)Rect(g,0,0,1280,720,Color::FromArgb(static_cast<int>((1-reloj/0.78f)*180),4,9,16));
            if(indiceCierre>=0)Sub(g,"Bola de Nieve: Napoleón ha caído. Salgan, ya pueden salir.\nSomos libres… y esta vez, la granja será de todos.");
            return;
        }
        if(acto==ActoDuelo::TresMeses) {
            g->Clear(Color::FromArgb(255,9,14,19));
            String^ rotulo="Tres meses después";
            SizeF size=g->MeasureString(rotulo,titulo);
            float alpha=SigiloGeo::Acotar(Math::Min(reloj/0.48f,(2.55f-reloj)/0.45f),0,1);
            Escribir(g,rotulo,titulo,Color::FromArgb(static_cast<int>(alpha*255),231,218,188),(1280-size.Width)/2,(720-size.Height)/2);
            return;
        }
        if(acto==ActoDuelo::Perspectivas) {
            PintarPerspectivas(g);
            return;
        }
        if(acto==ActoDuelo::Creditos) {
            g->DrawImageUnscaled(cuervoReflexion,0,0);
            Sub(g,"La próxima vez que alguien diga «es por el bien de todos»,\n¿quién se atreverá a preguntar a quiénes incluye ese «todos»?");
            Rect(g,1021,14,224,35,Color::FromArgb(167,12,16,19));
            Escribir(g,"Enter  ·  Volver al menú",detalle,Color::White,1034,21);
            return;
        }
        if(acto==ActoDuelo::Epilogo) {
            gifEpilogo->Pintar(g,reloj,true);
            if(indiceCierre>=0)Sub(g,Parlamentos(indiceCierre));
            return;
        }

        PintarCampo(g,debug);
        if(acto==ActoDuelo::Victoria) {
            if(indiceCierre>=0)Sub(g,indiceCierre==0?"Bola de Nieve: Gané…":"Bola de Nieve: Ojalá hubieras llegado hasta aquí conmigo, Boxer.");
        } else if(acto==ActoDuelo::Derrota) {
            RebelionGranja::dibujarDerrota(g,1280,720,
                fuerte?"Napoleón transformado alcanzó a Bola de Nieve.":"Napoleón alcanzó a Bola de Nieve en el campo.",
                Color::FromArgb(18,17,24));
        } else HUD(g);
        if(pausa) {
            Rect(g,0,0,1280,720,Color::FromArgb(150,0,0,0));
            Escribir(g,"PAUSA",titulo,Color::White,573,295);
            Escribir(g,"Esc para continuar",texto,Color::White,534,355);
        }
    }
};
}
