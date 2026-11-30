#pragma once
#include "MicProbe.h"
#include "../Sonido.h"
#include "GeometriaSigilo.h"
#include <cmath>

using namespace System;
using namespace System::Collections::Generic;
using namespace System::Diagnostics;
using namespace System::Drawing;
using namespace System::Drawing::Drawing2D;
using namespace System::Drawing::Imaging;
using namespace System::IO;
using namespace System::Media;
using namespace System::Web::Script::Serialization;
using namespace System::Windows::Forms;

#include "DueloSigilo.h"

namespace NivelSigilo {

public enum class Etapa { Menu, Perros, Reencuentro, Guardias, Muerte, Completo, Duelo };
private enum class ModoEnemigo { Patrulla, Investiga, Persigue, Busca };
private enum class Piso { Suelo, Escalera, Altillo };

ref class Zona {
public:
    List<PointF>^ puntos;
    float vision=1,velocidad=1;
};

ref class Capa {
public:
    Bitmap^ imagen;
    float x,y,frenteY;
};

ref class Escena {
public:
    Image^ gif;
    String^ rutaAudio;
    array<double>^ finCuadro;
    int indice=-1;
};

ref class Enemigo {
public:
    bool perro,activo,moviendo,ladro,metaValida;
    PointF pos,origen,ultimoRastro,meta;
    float radio,angulo,alcance,semiangulo,oido,sospecha,espera,recarga,recalcular,animacion,giroBusqueda;
    int indiceRuta,indiceCamino;
    ModoEnemigo modo;
    List<PointF>^ ruta;
    List<PointF>^ camino=gcnew List<PointF>();
    List<float>^ rayos=gcnew List<float>(100);
    array<PointF>^ cono=gcnew array<PointF>(100);
    array<PointF>^ conoPantalla=gcnew array<PointF>(100);
    int puntosCono;
    PointF origenCono;
    float anguloCono;
};

ref class ElementoDibujo : public IComparable<ElementoDibujo^> {
public:
    float y;
    int clase;
    Object^ objeto;
    ElementoDibujo(int tipo,Object^ dato) : clase(tipo),objeto(dato) {}
    virtual int CompareTo(ElementoDibujo^ otro) { return y<otro->y ? -1 : y>otro->y ? 1 : clase-otro->clase; }
};

public ref class FrmSigilo : public Form {
private:
    Bitmap^ mapa;
    array<Bitmap^>^ bola;
    array<Bitmap^>^ perro;
    array<Bitmap^>^ guardia;
    array<Bitmap^>^ napoleon;
    array<Bitmap^>^ boxer;
    Bitmap^ caidaBola;
    Enemigo^ atacanteFinal;
    DueloSigilo^ duelo;
    Escena^ reencuentro;
    Escena^ muerte;
    Escena^ escena;
    int tramoGuardado,musicaActual=-1;
    Action<int>^ guardarTramo;
    SoundPlayer^ sonidoDisparo;
    SoundPlayer^ sonidoPerro;
    List<Zona^>^ escondites=gcnew List<Zona^>();
    List<Enemigo^>^ enemigos=gcnew List<Enemigo^>();
    List<ElementoDibujo^>^ elementos=gcnew List<ElementoDibujo^>();
    List<ElementoDibujo^>^ orden=gcnew List<ElementoDibujo^>();
    Timer^ reloj;
    Stopwatch^ cronometro=Stopwatch::StartNew();
    Stopwatch^ escenaReloj=gcnew Stopwatch();
    MicProbe* micro;
    SigiloGeo::Mapa* mapaGeo;
    SigiloGeo::Poligono* escalera;
    SigiloGeo::Poligono* altillo;
    SigiloGeo::Navegacion* rutasPerros;
    SigiloGeo::Navegacion* rutasGuardias;
    SigiloGeo::Navegacion* rutasBoxer;
    array<bool>^ teclas=gcnew array<bool>(256);
    Etapa etapa=Etapa::Menu;
    Piso piso=Piso::Suelo;
    PointF pieEscalera,cimaEscalera,ultimoSuelo;
    PointF inicioJugador,inicioBoxer,checkpointGuardias,posNapoleon,metaBoxer,metaNapoleon;
    float radioJugador,radioBoxer,radioReencuentro,radioNapoleon;
    float x,y,cameraX,cameraY,boxerX,boxerY;
    float tiempo,jugadorAnimacion,boxerAnimacion;
    double ultimoTic;
    float vidaInvulnerable,ondaRuido,ruidoX,ruidoY,ruidoRadio,ruidoRecarga,pasosRecarga;
    float medidorVision,disparoVisual,disparoX,disparoY;
    float microNivel,microUmbral=0.025f,microFondo,microAlto,microAviso;
    float boxerRecalcular;
    int vida=3,direccion=3,boxerDireccion=2,boxerIndiceCamino,camaraPixelX,camaraPixelY;
    bool agachado,microHabilitado,pausa,debug,pildoraRecibida,cargado;
    bool jugadorMoviendo,boxerMoviendo,lienzoValido,resolucionReloj;
    String^ errorCarga="";
    List<PointF>^ boxerCamino=gcnew List<PointF>();
    PointF disparoDestino;
    unsigned char* pixeles;
    Bitmap^ lienzo;
    Graphics^ lienzoG;
    array<System::Drawing::Font^>^ fuentes=gcnew array<System::Drawing::Font^>(80);
    SolidBrush^ pincel=gcnew SolidBrush(Color::White);
    Pen^ trazo=gcnew Pen(Color::White);

    static float Numero(Object^ dato) { return Convert::ToSingle(dato); }
    static System::Collections::IList^ Lista(Object^ dato) { return safe_cast<System::Collections::IList^>(dato); }
    static System::Collections::IDictionary^ Dic(Object^ dato) { return safe_cast<System::Collections::IDictionary^>(dato); }
    static float Limitar(float v,float a,float b) { return v<a?a:v>b?b:v; }
    static SigiloGeo::Punto Geo(PointF p) { return {p.X,p.Y}; }
    static PointF Dibujo(SigiloGeo::Punto p) { return PointF(p.x,p.y); }
    static float Dist(PointF a,PointF b) { return std::sqrt(SigiloGeo::Dist2(Geo(a),Geo(b))); }
    static PointF Punto(Object^ dato) { System::Collections::IList^ a=Lista(dato);return PointF(Numero(a[0]),Numero(a[1])); }
    static List<PointF>^ Puntos(Object^ dato) {
        List<PointF>^ puntos=gcnew List<PointF>();
        for each(Object^ p in Lista(dato))puntos->Add(Punto(p));
        return puntos;
    }
    static std::vector<SigiloGeo::Punto> Vertices(Object^ dato) {
        std::vector<SigiloGeo::Punto> puntos;
        for each(Object^ p in Lista(dato))puntos.push_back(Geo(Punto(p)));
        if(puntos.size()<3)throw gcnew InvalidDataException("Polígono incompleto en mapa_sigilo.json");
        return puntos;
    }
    static bool Contiene(List<PointF>^ poligono,PointF p) {
        bool dentro=false;
        for(int i=0,j=poligono->Count-1;i<poligono->Count;j=i++) {
            PointF a=poligono[j],b=poligono[i];
            if((a.Y>p.Y)!=(b.Y>p.Y) && p.X<a.X+(b.X-a.X)*(p.Y-a.Y)/(b.Y-a.Y))dentro=!dentro;
        }
        return dentro;
    }
    static float Angulo(PointF a,PointF b) { return std::atan2(b.Y-a.Y,b.X-a.X); }
    static float Diferencia(float a,float b) { return std::remainder(a-b,6.28318531f); }
    static int Direccion(float dx,float dy) {
        if(std::abs(dx)>std::abs(dy))return dx<0?2:3;
        return dy<0?1:0;
    }
    System::Drawing::Font^ Fuente(int tam,bool negrita) {
        int clave=tam*2+(negrita?1:0);
        if(fuentes[clave]==nullptr)
            fuentes[clave]=gcnew System::Drawing::Font("Segoe UI",static_cast<float>(tam),
                negrita?System::Drawing::FontStyle::Bold:System::Drawing::FontStyle::Regular);
        return fuentes[clave];
    }
    String^ Asset(String^ relativo) { return Path::Combine(Path::Combine(Application::StartupPath,"assets","sigilo"),relativo); }
    static Bitmap^ Rapida(Image^ origen) {
        Bitmap^ bmp=gcnew Bitmap(origen->Width,origen->Height,PixelFormat::Format32bppPArgb);
        Graphics^ g=Graphics::FromImage(bmp);
        g->CompositingMode=CompositingMode::SourceCopy;
        g->DrawImageUnscaled(origen,0,0);
        delete g; delete origen; return bmp;
    }
    array<Bitmap^>^ CargarHoja(String^ nombre,int ancho,int alto) {
        Image^ hoja=Rapida(Image::FromFile(Asset("sprites\\"+nombre+".png")));
        array<Bitmap^>^ cuadros=gcnew array<Bitmap^>(64);
        for(int n=0;n<cuadros->Length;++n) {
            Bitmap^ bmp=gcnew Bitmap(ancho,alto,PixelFormat::Format32bppPArgb);
            Graphics^ g=Graphics::FromImage(bmp);
            g->InterpolationMode=InterpolationMode::HighQualityBilinear;
            g->CompositingMode=CompositingMode::SourceCopy;
            g->DrawImage(hoja,System::Drawing::Rectangle(0,0,ancho,alto),System::Drawing::Rectangle((n%8)*256,(n/8)*256,256,256),GraphicsUnit::Pixel);
            delete g;cuadros[n]=bmp;
        }
        delete hoja;
        return cuadros;
    }
    Escena^ CargarEscena(String^ nombre) {
        Escena^ a=gcnew Escena();
        a->gif=Image::FromFile(Asset("cinematicas\\"+nombre+".gif"));
        int count=a->gif->GetFrameCount(FrameDimension::Time);
        array<Byte>^ demoras=a->gif->GetPropertyItem(0x5100)->Value;
        a->finCuadro=gcnew array<double>(count);
        double duracion=0;
        for(int n=0;n<count;++n) {
            duracion+=(n*4+4<=demoras->Length ? Math::Max(1,BitConverter::ToInt32(demoras,n*4))/100.0 : 1.0/6.0);
            a->finCuadro[n]=duracion;
        }
        a->rutaAudio=Asset("cinematicas\\"+nombre+".wav");
        return a;
    }
    Capa^ CrearCapa(System::Collections::IDictionary^ d) {
        List<array<PointF>^>^ contornos=gcnew List<array<PointF>^>();
        float left=static_cast<float>(mapa->Width),top=static_cast<float>(mapa->Height),right=0,bottom=0;
        for each(Object^ raw in Lista(d["maskPolygons"])) {
            array<PointF>^ puntos=Puntos(raw)->ToArray();
            for(int i=0;i<puntos->Length;++i) {
                PointF p(puntos[i].X*2,puntos[i].Y*2);puntos[i]=p;
                left=Math::Min(left,p.X);top=Math::Min(top,p.Y);right=Math::Max(right,p.X);bottom=Math::Max(bottom,p.Y);
            }
            contornos->Add(puntos);
        }
        Capa^ c=gcnew Capa();c->x=left/2;c->y=top/2;c->frenteY=Numero(d["frontY"]);
        c->imagen=gcnew Bitmap(static_cast<int>(right-left),static_cast<int>(bottom-top),PixelFormat::Format32bppPArgb);
        Graphics^ g=Graphics::FromImage(c->imagen);
        System::Drawing::Region^ mascara=gcnew System::Drawing::Region();mascara->MakeEmpty();
        for each(array<PointF>^ puntos in contornos) {
            for(int i=0;i<puntos->Length;++i)puntos[i]=PointF(puntos[i].X-left,puntos[i].Y-top);
            GraphicsPath^ borde=gcnew GraphicsPath();borde->AddPolygon(puntos);mascara->Union(borde);delete borde;
        }
        g->SetClip(mascara,CombineMode::Replace);
        g->CompositingMode=CompositingMode::SourceCopy;
        g->DrawImageUnscaled(mapa,-static_cast<int>(left),-static_cast<int>(top));
        delete mascara;delete g;
        return c;
    }
    void Cargar() {
        mapa=Rapida(Image::FromFile(Asset("mapa\\mundo.png")));
        caidaBola=Rapida(Image::FromFile(Path::Combine(Application::StartupPath,"assets","caida_bola.png")));
        bola=CargarHoja("bola",106,106);perro=CargarHoja("perro",119,119);
        guardia=CargarHoja("guardia",112,124);napoleon=CargarHoja("napoleon",126,144);boxer=CargarHoja("boxer",162,162);
        sonidoDisparo=gcnew SoundPlayer(Asset("cinematicas\\disparo.wav"));sonidoDisparo->Load();
        sonidoPerro=gcnew SoundPlayer(Asset("cinematicas\\perro_alerta.wav"));sonidoPerro->Load();
        reencuentro=CargarEscena("reencuentro");muerte=CargarEscena("boxer_muerte");
        JavaScriptSerializer^ json=gcnew JavaScriptSerializer();
        System::Collections::IDictionary^ datos=Dic(json->DeserializeObject(File::ReadAllText(Asset("datos\\mapa_sigilo.json"))));
        mapaGeo=new SigiloGeo::Mapa(Vertices(datos["worldBounds"]));
        for each(Object^ item in Lista(datos["obstacles"])) {
            System::Collections::IDictionary^ d=Dic(item);
            mapaGeo->solidos.push_back({SigiloGeo::Poligono(Vertices(d["polygon"])),
                Convert::ToBoolean(d["blocksSight"]),Convert::ToBoolean(d["blocksShots"])});
        }
        for each(Object^ item in Lista(datos["concealment"])) {
            System::Collections::IDictionary^ d=Dic(item);Zona^ a=gcnew Zona();
            a->puntos=Puntos(d["polygon"]);a->vision=Numero(d["visionMultiplier"]);a->velocidad=Numero(d["speedMultiplier"]);
            escondites->Add(a);
        }
        System::Collections::IDictionary^ subida=Dic(Lista(datos["stairs"])[0]);
        escalera=new SigiloGeo::Poligono(Vertices(subida["polygon"]));
        altillo=new SigiloGeo::Poligono(Vertices(Dic(Lista(datos["upperLevel"])[0])["polygon"]));
        pieEscalera=Punto(subida["start"]);cimaEscalera=Punto(subida["end"]);
        elementos->Add(gcnew ElementoDibujo(0,nullptr));
        elementos->Add(gcnew ElementoDibujo(1,nullptr));
        elementos->Add(gcnew ElementoDibujo(4,nullptr));
        for each(Object^ item in Lista(datos["occluders"])) {
            elementos->Add(gcnew ElementoDibujo(3,CrearCapa(Dic(item))));
        }
        for each(Object^ item in Lista(datos["actors"])) {
            System::Collections::IDictionary^ d=Dic(item);String^ tipo=Convert::ToString(d["type"]);
            PointF pos=Punto(d["spawn"]);
            if(tipo=="player"){inicioJugador=pos;radioJugador=Numero(d["radius"]);continue;}
            if(tipo=="ally"){inicioBoxer=pos;radioBoxer=Numero(d["radius"]);continue;}
            if(tipo=="story"){posNapoleon=pos;continue;}
            Enemigo^ e=gcnew Enemigo();
            e->origen=pos;e->perro=tipo=="blackDog";e->radio=Numero(d["radius"]);
            e->alcance=Numero(d["visionRange"]);e->semiangulo=Numero(d["visionHalfAngleDegrees"])*3.14159265f/180.0f;
            e->oido=Numero(d["hearingRange"]);e->ruta=Puntos(d["route"]);
            enemigos->Add(e);elementos->Add(gcnew ElementoDibujo(2,e));
        }
        checkpointGuardias=Punto(Lista(datos["checkpointLocations"])[1]);
        System::Collections::IDictionary^ acto1=Dic(Lista(datos["storyTriggers"])[0]);
        System::Collections::IDictionary^ acto2=Dic(Lista(datos["storyTriggers"])[1]);
        metaBoxer=Punto(acto1["center"]);radioReencuentro=Numero(acto1["radius"]);
        metaNapoleon=Punto(acto2["center"]);radioNapoleon=Numero(acto2["radius"]);
        int ancho=mapa->Width/2,alto=mapa->Height/2;
        for each(Enemigo^ e in enemigos) {
            if(e->perro && rutasPerros==nullptr)rutasPerros=new SigiloGeo::Navegacion(*mapaGeo,e->radio,ancho,alto);
            if(!e->perro && rutasGuardias==nullptr)rutasGuardias=new SigiloGeo::Navegacion(*mapaGeo,e->radio,ancho,alto);
        }
        rutasBoxer=new SigiloGeo::Navegacion(*mapaGeo,radioBoxer,ancho,alto);
        Restablecer(false);
        duelo=gcnew DueloSigilo(Asset("duelo"),bola,napoleon,sonidoDisparo);
        cargado=true;
    }

    bool Libre(PointF p,float radio) { return mapaGeo->Libre(Geo(p),radio); }
    bool VistaLibre(PointF desde,PointF hasta,bool bala) { return mapaGeo->Rayo(Geo(desde),Geo(hasta),bala)>=0.99999f; }
    bool Contacto(PointF a,PointF b,float alcance) {
        return Dist(a,b)<alcance && mapaGeo->Paso(Geo(a),Geo(b),1.0f);
    }
    Zona^ Cobertura(PointF p) {
        Zona^ mejor=nullptr;
        for each(Zona^ a in escondites)
            if((mejor==nullptr||a->vision<mejor->vision) && Contiene(a->puntos,p))mejor=a;
        return mejor;
    }
    float ProgresoEscalera(PointF p) {
        SigiloGeo::Punto eje=Geo(cimaEscalera)-Geo(pieEscalera);
        return SigiloGeo::Producto(Geo(p)-Geo(pieEscalera),eje)/SigiloGeo::Producto(eje,eje);
    }
    bool SuperficieElevada(PointF p) {
        return escalera->Contiene(Geo(p)) || altillo->Contiene(Geo(p));
    }
    bool DentroElevado(PointF p) {
        if(!SuperficieElevada(p))return false;
        const float diagonal=0.70710678f;
        for(int i=0;i<8;++i) {
            const float dx[]={1,diagonal,0,-diagonal,-1,-diagonal,0,diagonal};
            const float dy[]={0,diagonal,1,diagonal,0,-diagonal,-1,-diagonal};
            if(!SuperficieElevada(PointF(p.X+dx[i]*radioJugador,p.Y+dy[i]*radioJugador)))return false;
        }
        return true;
    }
    bool PasoJugador(PointF antes,PointF destino,Piso% nivel) {
        float t=ProgresoEscalera(destino);
        if(nivel==Piso::Suelo) {
            if(t<=0.20f && t>=-0.1f && t>ProgresoEscalera(antes)+0.001f && DentroElevado(destino) &&
               escalera->Contiene(Geo(destino))) {
                nivel=Piso::Escalera;
                return true;
            }
            return mapaGeo->Paso(Geo(antes),Geo(destino),radioJugador);
        }
        if(nivel==Piso::Escalera && t<0.13f && t<ProgresoEscalera(antes) && Libre(destino,radioJugador)) {
            nivel=Piso::Suelo;
            return true;
        }
        if(!DentroElevado(destino))return false;
        bool enAltillo=altillo->Contiene(Geo(destino));
        bool enEscalera=escalera->Contiene(Geo(destino));
        if(nivel==Piso::Escalera && t>=0.86f && enAltillo)nivel=Piso::Altillo;
        else if(nivel==Piso::Altillo && !enAltillo && enEscalera && t>=0.77f)nivel=Piso::Escalera;
        else if(nivel==Piso::Altillo?!enAltillo:!enEscalera)return false;
        return true;
    }
    static bool SeSolapa(PointF antes,PointF destino,PointF actor,float radio) {
        float distancia=SigiloGeo::Dist2(Geo(destino),Geo(actor));
        return distancia<radio*radio && distancia<SigiloGeo::Dist2(Geo(antes),Geo(actor));
    }
    bool DesplazarJugador(PointF antes,PointF destino) {
        Piso nuevo=piso;
        if(!PasoJugador(antes,destino,nuevo))return false;
        if(nuevo==Piso::Suelo) {
            for each(Enemigo^ e in enemigos)
                if(e->activo && SeSolapa(antes,destino,e->pos,radioJugador+e->radio))return false;
            if(SeSolapa(antes,destino,PointF(boxerX,boxerY),radioJugador+radioBoxer))return false;
            if(etapa==Etapa::Guardias && SeSolapa(antes,destino,posNapoleon,radioJugador+10.0f))return false;
        }
        piso=nuevo;
        return true;
    }
    void BuscarCamino(List<PointF>^ puntos,PointF a,PointF b,SigiloGeo::Navegacion* nav) {
        puntos->Clear();
        for(SigiloGeo::Punto p:nav->Camino(Geo(a),Geo(b)))puntos->Add(Dibujo(p));
    }
    void PonerCamino(Enemigo^ e,PointF destino) {
        BuscarCamino(e->camino,e->pos,destino,e->perro?rutasPerros:rutasGuardias);
        e->indiceCamino=0;e->meta=destino;e->metaValida=true;
    }
    bool CaminarCamino(PointF% pos,List<PointF>^ camino,int% indice,float velocidad,float dt,float radio) {
        PointF inicio=pos;
        float avance=velocidad*dt;
        while(indice<camino->Count && avance>0.001f) {
            PointF meta=camino[indice];
            float d=Dist(pos,meta);
            if(d<0.05f){++indice;continue;}
            float paso=Math::Min(d,Math::Min(avance,2.5f));
            PointF dest(pos.X+(meta.X-pos.X)*paso/d,pos.Y+(meta.Y-pos.Y)*paso/d);
            if(!mapaGeo->Paso(Geo(pos),Geo(dest),radio) ||
               (piso==Piso::Suelo && SeSolapa(pos,dest,PointF(x,y),radio+radioJugador)))break;
            pos=dest;avance-=paso;
            if(d-paso<0.05f)++indice;
        }
        return Dist(inicio,pos)>0.01f;
    }
    void Ladrar(Enemigo^ e) {
        if(e->perro&&!e->ladro){sonidoPerro->Play();e->ladro=true;}
    }
    void EmitirRuido(float radio) {
        if(ruidoRecarga>0)return;
        ruidoRecarga=0.62f;ondaRuido=0.8f;ruidoX=x;ruidoY=y;ruidoRadio=radio;
        PointF origen(x,y);
        for each(Enemigo^ e in enemigos) {
            float audible=Math::Min(e->oido,radio);
            if(!e->activo || Dist(e->pos,origen)>audible)continue;
            if(!VistaLibre(e->pos,origen,false) && Dist(e->pos,origen)>audible*0.62f)continue;
            Ladrar(e);
            if(e->modo!=ModoEnemigo::Persigue)e->modo=ModoEnemigo::Investiga;
            e->ultimoRastro=piso==Piso::Suelo?origen:ultimoSuelo;
            e->espera=e->modo==ModoEnemigo::Persigue?3.1f:5.5f;
            e->metaValida=false;
        }
    }
    void Restablecer(bool faseGuardias) {
        atacanteFinal=nullptr;
        PointF salida=faseGuardias?checkpointGuardias:inicioJugador;
        x=salida.X;y=salida.Y;piso=Piso::Suelo;ultimoSuelo=salida;
        boxerX=inicioBoxer.X;boxerY=inicioBoxer.Y;boxerCamino->Clear();
        boxerIndiceCamino=0;boxerRecalcular=0;boxerMoviendo=jugadorMoviendo=false;
        direccion=3;boxerDireccion=2;vida=RebelionGranja::ParametrosJuego::Valor(RebelionGranja::AjusteJuego::VidasSigilo);
        jugadorAnimacion=boxerAnimacion=medidorVision=ondaRuido=ruidoRecarga=pasosRecarga=disparoVisual=0;
        microAlto=0;
        for each(Enemigo^ e in enemigos) {
            e->activo=(e->perro!=faseGuardias);e->modo=ModoEnemigo::Patrulla;e->sospecha=e->espera=e->recarga=e->recalcular=0;
            e->pos=e->origen;e->angulo=e->ruta->Count>1?Angulo(e->pos,e->ruta[1]):0;
            e->indiceRuta=e->ruta->Count>1?1:0;e->indiceCamino=0;
            e->camino->Clear();e->ladro=e->metaValida=e->moviendo=false;e->animacion=0;e->puntosCono=0;
        }
        cameraX=Limitar(x-320,0,mapa->Width/2.0f-640);
        cameraY=Limitar(y-180,0,mapa->Height/2.0f-360);
    }
    bool Herir(Enemigo^ atacante) {
        if(vidaInvulnerable>0)return false;
        --vida;vidaInvulnerable=2.0f;
        if(vida>0)return false;
        atacanteFinal=atacante;
        agachado=false;jugadorMoviendo=false;disparoVisual=0;ondaRuido=0;
        Array::Clear(teclas,0,teclas->Length);
        micro->Stop();
        cameraX=Limitar((x+atacante->pos.X)*0.5f-320,0,mapa->Width/2.0f-640);
        cameraY=Limitar((y+atacante->pos.Y)*0.5f-180,0,mapa->Height/2.0f-360);
        return true;
    }
    bool ActualizarEnemigo(Enemigo^ e,float dt,float ocultamiento) {
        if(!e->activo)return false;
        e->recarga=Math::Max(0.0f,e->recarga-dt);
        e->recalcular-=dt;
        PointF jugador(x,y);
        float d=Dist(e->pos,jugador),hacia=Angulo(e->pos,jugador);
        bool nivelVisible=piso==Piso::Suelo || (piso==Piso::Escalera && ProgresoEscalera(jugador)<0.40f);
        bool ve=nivelVisible && d<e->alcance*ocultamiento &&
            std::abs(Diferencia(hacia,e->angulo))<=e->semiangulo && VistaLibre(e->pos,jugador,false);
        if(ve) {
            e->sospecha=Limitar(e->sospecha+dt*(e->perro?0.9f:1.4f),0,1.2f);
            if(e->sospecha>(e->perro?0.62f:0.45f)) {
                if(e->modo!=ModoEnemigo::Persigue){e->metaValida=false;Ladrar(e);}
                e->modo=ModoEnemigo::Persigue;
            }
            if(e->modo==ModoEnemigo::Persigue) {
                e->ultimoRastro=piso==Piso::Suelo?jugador:ultimoSuelo;e->espera=3.1f;
            }
            medidorVision=Math::Max(medidorVision,e->sospecha);
        } else e->sospecha=Math::Max(0.0f,e->sospecha-dt*0.46f);

        PointF antes=e->pos;
        e->moviendo=false;
        if(e->modo==ModoEnemigo::Patrulla && e->ruta->Count>0) {
            if(e->metaValida && e->indiceCamino>=e->camino->Count && e->espera>0) {
                e->espera-=dt;
                return false;
            }
            if(!e->metaValida || e->indiceCamino>=e->camino->Count) {
                if(e->metaValida)e->indiceRuta=(e->indiceRuta+1)%e->ruta->Count;
                PonerCamino(e,e->ruta[e->indiceRuta]);e->espera=e->perro?0.8f:0.5f;
            }
            e->moviendo=CaminarCamino(e->pos,e->camino,e->indiceCamino,e->perro?60.0f:55.0f,dt,e->radio);
        } else if(e->modo==ModoEnemigo::Investiga || e->modo==ModoEnemigo::Persigue) {
            e->espera-=dt;
            if(!e->metaValida || (e->recalcular<=0 && Dist(e->meta,e->ultimoRastro)>12.0f)) {
                PonerCamino(e,e->ultimoRastro);e->recalcular=0.24f;
            }
            bool aDistanciaDeAtaque=e->modo==ModoEnemigo::Persigue && piso==Piso::Suelo &&
                (e->perro?Contacto(e->pos,jugador,e->radio+radioJugador+4):ve && d<110);
            if(!aDistanciaDeAtaque && (!e->perro || e->recarga<0.75f))
                e->moviendo=CaminarCamino(e->pos,e->camino,e->indiceCamino,e->perro?97.0f:82.0f,dt,e->radio);
            if(e->espera<=0 || (!ve && e->indiceCamino>=e->camino->Count)) {
                e->modo=ModoEnemigo::Busca;e->espera=e->perro?2.35f:1.85f;e->giroBusqueda=e->angulo;
            }
        } else {
            e->espera-=dt;
            e->angulo=e->giroBusqueda+std::sin((2.4f-e->espera)*2.6f)*1.40f;
            if(e->espera<=0) {
                e->modo=ModoEnemigo::Patrulla;e->metaValida=false;e->ladro=false;e->sospecha=0;
            }
        }
        if(e->moviendo)e->animacion+=dt*(e->modo==ModoEnemigo::Persigue?15.0f:11.0f);
        else e->animacion=0;
        if(ve && e->modo==ModoEnemigo::Persigue && !e->moviendo)
            e->angulo+=Limitar(Diferencia(hacia,e->angulo),-dt*9.0f,dt*9.0f);
        else if(e->moviendo) {
            float giro=Diferencia(Angulo(antes,e->pos),e->angulo);
            e->angulo+=Limitar(giro,-dt*12.0f,dt*12.0f);
        }

        if(e->modo!=ModoEnemigo::Persigue || e->recarga>0 || piso!=Piso::Suelo)return false;
        if(e->perro && Contacto(e->pos,jugador,e->radio+radioJugador+4)) {
            e->recarga=1.1f;
            if(vidaInvulnerable<=0) {
                float a=Angulo(jugador,e->pos);
                PointF retroceso(e->pos.X+std::cos(a)*11,e->pos.Y+std::sin(a)*11);
                if(mapaGeo->Paso(Geo(e->pos),Geo(retroceso),e->radio))e->pos=retroceso;
            }
            return Herir(e);
        }
        if(!e->perro && ve && e->sospecha>=0.85f && VistaLibre(e->pos,jugador,true)) {
            e->recarga=2.0f;disparoVisual=0.16f;disparoX=e->pos.X;disparoY=e->pos.Y;disparoDestino=jugador;
            sonidoDisparo->Play();
            return Herir(e);
        }
        return false;
    }
    void IniciarEscena(Escena^ a,Etapa nuevaEtapa) {
        if(escena!=nullptr)RebelionGranja::Sonido::cortarVoz();
        etapa=nuevaEtapa;escena=a;
        micro->Stop();microAlto=0;
        SincronizarNivel();
        escena->indice=-1;RebelionGranja::Sonido::vozRuta(escena->rutaAudio);escenaReloj->Restart();
    }
    void TerminarEscena() {
        RebelionGranja::Sonido::cortarVoz();escena=nullptr;
        if(etapa==Etapa::Reencuentro) {
            etapa=Etapa::Guardias;
            int vidaGuardada=vida;
            Restablecer(true);
            vida=vidaGuardada;vidaInvulnerable=0;
        } else {
            etapa=Etapa::Duelo;pildoraRecibida=true;
            Array::Clear(teclas,0,teclas->Length);duelo->Inicio(true);
        }
        if(microHabilitado && etapa==Etapa::Guardias && !micro->Start()){microHabilitado=false;microAviso=3;}
    }
    void MoverJugador(float dt) {
        jugadorMoviendo=false;
        float dx=(teclas['D']||teclas[(int)Keys::Right]?1.0f:0.0f)-(teclas['A']||teclas[(int)Keys::Left]?1.0f:0.0f);
        float dy=(teclas['S']||teclas[(int)Keys::Down]?1.0f:0.0f)-(teclas['W']||teclas[(int)Keys::Up]?1.0f:0.0f);
        float mag=std::sqrt(dx*dx+dy*dy);
        if(mag<0.01f){jugadorAnimacion=0;return;}
        bool corre=!agachado && teclas[(int)Keys::ShiftKey];
        Zona^ zona=piso==Piso::Suelo?Cobertura(PointF(x,y)):nullptr;
        float velocidad=(agachado?65.0f:corre?165.0f:116.0f)*(zona==nullptr?1.0f:zona->velocidad);
        int partes=Math::Max(1,static_cast<int>(std::ceil(velocidad*dt/2.5f)));
        float paso=velocidad*dt/(partes*mag);
        PointF pos(x,y);
        for(int i=0;i<partes;++i) {
            PointF nuevo(pos.X+dx*paso,pos.Y+dy*paso);
            if(DesplazarJugador(pos,nuevo))pos=nuevo;
            else if(dx!=0 && DesplazarJugador(pos,PointF(nuevo.X,pos.Y)))pos.X=nuevo.X;
            else if(dy!=0 && DesplazarJugador(pos,PointF(pos.X,nuevo.Y)))pos.Y=nuevo.Y;
            else break;
            if(piso==Piso::Suelo)ultimoSuelo=pos;
        }
        jugadorMoviendo=Dist(PointF(x,y),pos)>0.001f;
        x=pos.X;y=pos.Y;
        if(jugadorMoviendo)jugadorAnimacion+=dt*(agachado?8.0f:corre?16.0f:12.0f);else jugadorAnimacion=0;
        direccion=Direccion(dx,dy);
        if(jugadorMoviendo && corre && pasosRecarga<=0){EmitirRuido(180);pasosRecarga=0.5f;}
    }
    void SeguirBoxer(float dt) {
        PointF caballo(boxerX,boxerY),jugador=piso==Piso::Suelo?PointF(x,y):ultimoSuelo;
        boxerMoviendo=false;boxerRecalcular-=dt;
        if(Contacto(caballo,jugador,58.0f)){boxerAnimacion=0;return;}
        if(boxerRecalcular<=0 && (boxerIndiceCamino>=boxerCamino->Count || Dist(jugador,metaBoxerSeguimiento)>14.0f)) {
            BuscarCamino(boxerCamino,caballo,jugador,rutasBoxer);boxerIndiceCamino=0;
            metaBoxerSeguimiento=jugador;boxerRecalcular=0.32f;
        }
        boxerMoviendo=CaminarCamino(caballo,boxerCamino,boxerIndiceCamino,127,dt,radioBoxer);
        if(boxerMoviendo){boxerAnimacion+=dt*11.0f;boxerDireccion=Direccion(caballo.X-boxerX,caballo.Y-boxerY);}
        else boxerAnimacion=0;
        boxerX=caballo.X;boxerY=caballo.Y;
    }
    PointF metaBoxerSeguimiento;
    void CambiarImagen() {
        lienzoValido=false;
        Invalidate();
    }
    float Eje(Keys positivo,Keys negativo,int letraPos,int letraNeg) {
        return (teclas[(int)positivo]||teclas[letraPos]?1.0f:0.0f)-(teclas[(int)negativo]||teclas[letraNeg]?1.0f:0.0f);
    }
    void Tick(Object^,EventArgs^) {
        double ahora=cronometro->Elapsed.TotalSeconds;
        float dt=Limitar(static_cast<float>(ahora-ultimoTic),0,0.05f);ultimoTic=ahora;
        if(!cargado || pausa || atacanteFinal!=nullptr)return;
        SincronizarNivel();
        if(etapa==Etapa::Completo){duelo->Actualizar(dt,0,0);return;}
        if(escena!=nullptr) {
            double tiempoEscena=escenaReloj->Elapsed.TotalSeconds;
            int n=Math::Max(0,escena->indice);
            if(tiempoEscena>=escena->finCuadro[escena->finCuadro->Length-1]) {
                TerminarEscena();SincronizarNivel();CambiarImagen();
            } else {
                while(n+1<escena->finCuadro->Length && tiempoEscena>=escena->finCuadro[n])++n;
                if(n!=escena->indice){escena->indice=n;CambiarImagen();}
            }
            return;
        }
        if(etapa==Etapa::Duelo) {
            duelo->Actualizar(dt,Eje(Keys::Right,Keys::Left,'D','A'),Eje(Keys::Down,Keys::Up,'S','W'));
            if(duelo->Completado())etapa=Etapa::Completo;
            SincronizarNivel();CambiarImagen();
            return;
        }
        tiempo+=dt;vidaInvulnerable=Math::Max(0.0f,vidaInvulnerable-dt);
        ruidoRecarga-=dt;pasosRecarga-=dt;ondaRuido=Math::Max(0.0f,ondaRuido-dt);
        disparoVisual=Math::Max(0.0f,disparoVisual-dt);microAviso=Math::Max(0.0f,microAviso-dt);
        medidorVision=Math::Max(0.0f,medidorVision-dt*0.66f);
        MoverJugador(dt);
        if(microHabilitado && micro->Active()) {
            float segundos=0;float rms=micro->Poll(segundos);
            if(segundos>0) {
                microNivel=microNivel*0.53f+rms*0.47f;
                if(rms<microUmbral*0.7f)microFondo=microFondo*0.985f+rms*0.015f;
                float umbral=Math::Max(microUmbral,microFondo*2.8f);
                microAlto=rms>umbral?microAlto+segundos:Math::Max(0.0f,microAlto-segundos);
                if(microAlto>=0.12f){EmitirRuido(320);microAlto=0;}
            }
        }
        Zona^ zona=agachado && piso==Piso::Suelo?Cobertura(PointF(x,y)):nullptr;
        float ocultamiento=!agachado?1.0f:zona==nullptr?0.64f:zona->vision;
        bool alerta=false;
        for each(Enemigo^ e in enemigos) {
            if(ActualizarEnemigo(e,dt,ocultamiento)){CambiarImagen();return;}
            alerta|=e->activo && e->modo==ModoEnemigo::Persigue;
        }
        if(etapa==Etapa::Guardias)SeguirBoxer(dt);
        PointF jugador(x,y),caballo(boxerX,boxerY);
        if(!alerta && vidaInvulnerable<=0 && medidorVision<0.30f && piso==Piso::Suelo) {
            if(etapa==Etapa::Perros && Contacto(jugador,metaBoxer,radioReencuentro))
                IniciarEscena(reencuentro,Etapa::Reencuentro);
            else if(etapa==Etapa::Guardias && Contacto(jugador,metaNapoleon,radioNapoleon) &&
                    Contacto(caballo,metaNapoleon,radioNapoleon) && Contacto(caballo,jugador,96.0f))
                IniciarEscena(muerte,Etapa::Muerte);
        }
        cameraX=Limitar(cameraX+(x-320-cameraX)*Math::Min(1.0f,dt*8.0f),0,mapa->Width/2.0f-640);
        cameraY=Limitar(cameraY+(y-180-cameraY)*Math::Min(1.0f,dt*8.0f),0,mapa->Height/2.0f-360);
        CambiarImagen();
    }
    bool JugandoSigilo() {return atacanteFinal==nullptr && (etapa==Etapa::Perros || etapa==Etapa::Guardias);}
    void SincronizarNivel() {
        int tramo=etapa==Etapa::Completo?3:etapa==Etapa::Duelo?2:
            etapa==Etapa::Guardias || etapa==Etapa::Muerte?1:0;
        if(tramo!=tramoGuardado) {
            tramoGuardado=tramo;
            if(guardarTramo!=nullptr)guardarTramo(tramo);
        }
        bool pelea=etapa==Etapa::Duelo && duelo->MusicaDeCombate();
        bool suave=escena!=nullptr || etapa==Etapa::Duelo || etapa==Etapa::Completo;
        int modo=pelea?2:suave?1:0;
        if(musicaActual==modo)return;
        musicaActual=modo;
        if(pelea)RebelionGranja::Sonido::ambiente("duelo_integrado.wav");
        else RebelionGranja::Sonido::nivel(suave);
    }
    void CambiarPausa() {
        pausa=!pausa;
        Array::Clear(teclas,0,teclas->Length);teclas[(int)Keys::Escape]=true;
        agachado=false;
        if(pausa) {
            escenaReloj->Stop();micro->Stop();
            sonidoDisparo->Stop();sonidoPerro->Stop();
        } else {
            if(escena!=nullptr)escenaReloj->Start();
            if(microHabilitado && JugandoSigilo() && !micro->Start()){microHabilitado=false;microAviso=3;}
        }
        RebelionGranja::Sonido::pausar(pausa);
        duelo->Pausar(pausa);
        ultimoTic=cronometro->Elapsed.TotalSeconds;
        CambiarImagen();
    }

    void SiguienteCinematica() {
        if(!cargado || etapa==Etapa::Completo)return;
        if(pausa)CambiarPausa();
        Array::Clear(teclas,0,teclas->Length);teclas[(int)Keys::P]=true;
        agachado=false;
        if(etapa==Etapa::Menu || etapa==Etapa::Perros)
            IniciarEscena(reencuentro,Etapa::Reencuentro);
        else if(etapa==Etapa::Reencuentro || etapa==Etapa::Guardias)
            IniciarEscena(muerte,Etapa::Muerte);
        else {
            if(etapa==Etapa::Muerte){TerminarEscena();teclas[(int)Keys::P]=true;}
            duelo->SiguienteCinematica();
            if(duelo->Completado())etapa=Etapa::Completo;
        }
        ultimoTic=cronometro->Elapsed.TotalSeconds;
        CambiarImagen();
    }
    void TeclaAbajo(Object^,KeyEventArgs^ e) {
        int k=(int)e->KeyCode;
        if(k<0||k>=teclas->Length)return;
        bool nueva=!teclas[k];teclas[k]=true;
        if(e->KeyCode==Keys::C && !pausa)agachado=true;
        if(!nueva && e->KeyCode!=Keys::OemOpenBrackets && e->KeyCode!=Keys::OemCloseBrackets)return;
        if(e->KeyCode==Keys::Escape){
            if(cargado)CambiarPausa();else Close();
            return;
        }
        if(pausa){
            if(e->KeyCode==Keys::Q)Close();
            return;
        }
        if(atacanteFinal!=nullptr) {
            if(e->KeyCode==Keys::Enter || e->KeyCode==Keys::R) {
                Restablecer(etapa==Etapa::Guardias);
                vidaInvulnerable=0;
                if(microHabilitado && !micro->Start()){microHabilitado=false;microAviso=3;}
                ultimoTic=cronometro->Elapsed.TotalSeconds;
                CambiarImagen();
            }
            return;
        }
        if(e->KeyCode==Keys::P){SiguienteCinematica();SincronizarNivel();return;}
        if(e->KeyCode==Keys::R && etapa==Etapa::Duelo) {
            if(duelo->ReintentarDerrota()){SincronizarNivel();CambiarImagen();}
            return;
        }
        if(e->KeyCode==Keys::Enter && cargado) {
            if(escena!=nullptr) {
                TerminarEscena();
                teclas[k]=true;
            } else if(etapa==Etapa::Completo){Close();return;}
            else if(etapa==Etapa::Duelo) {
                duelo->Enter();
                if(duelo->Completado())etapa=Etapa::Completo;
            }
            ultimoTic=cronometro->Elapsed.TotalSeconds;
            SincronizarNivel();CambiarImagen();
            return;
        }
        if(etapa==Etapa::Duelo && !pausa) {
            if(e->KeyCode==Keys::Space)duelo->Embestir(Eje(Keys::Right,Keys::Left,'D','A'),Eje(Keys::Down,Keys::Up,'S','W'));
        }
        if(e->KeyCode==Keys::F3)debug=!debug;
        if(e->KeyCode==Keys::M && (etapa==Etapa::Perros||etapa==Etapa::Guardias)) {
            microHabilitado=!microHabilitado;microAlto=microNivel=microFondo=0;
            if(microHabilitado && !micro->Start()){microHabilitado=false;microAviso=3;}
            if(!microHabilitado)micro->Stop();
        }
        if(e->KeyCode==Keys::OemOpenBrackets)microUmbral=Limitar(microUmbral-0.005f,0.008f,0.3f);
        if(e->KeyCode==Keys::OemCloseBrackets)microUmbral=Limitar(microUmbral+0.005f,0.008f,0.3f);
        CambiarImagen();
    }
    void TeclaArriba(Object^,KeyEventArgs^ e) {
        int k=(int)e->KeyCode;if(k>=0&&k<teclas->Length)teclas[k]=false;
        if(e->KeyCode==Keys::C)agachado=false;
    }
    void PerderFoco(Object^,EventArgs^) { Array::Clear(teclas,0,teclas->Length);agachado=false; }
    void Reiniciar() {
        etapa=Etapa::Perros;pildoraRecibida=false;pausa=agachado=false;tiempo=vidaInvulnerable=0;
        Array::Clear(teclas,0,teclas->Length);
        Restablecer(false);
        if(microHabilitado && !micro->Start()){microHabilitado=false;microAviso=3;}
    }


    PointF Pantalla(PointF p) { return PointF(p.X*2-camaraPixelX,p.Y*2-camaraPixelY); }
    bool Visible(PointF p,float margen) {
        return p.X>=cameraX-margen && p.X<=cameraX+640+margen && p.Y>=cameraY-margen && p.Y<=cameraY+360+margen;
    }
    void RayosVertices(Enemigo^ e,const SigiloGeo::Poligono& poligono) {
        float r=e->alcance;
        if(!poligono.CruzaCaja(e->pos.X-r,e->pos.Y-r,e->pos.X+r,e->pos.Y+r))return;
        for(const auto& v:poligono.puntos) {
            float x=v.x-e->pos.X,y=v.y-e->pos.Y;
            if(x*x+y*y>r*r)continue;
            float a=Diferencia(std::atan2(y,x),e->angulo);
            if(std::abs(a)>=e->semiangulo)continue;
            e->rayos->Add(Math::Max(-e->semiangulo,a-0.0008f));
            e->rayos->Add(Math::Min(e->semiangulo,a+0.0008f));
        }
    }
    void ArmarCono(Enemigo^ e) {
        if(e->puntosCono!=0 && Dist(e->pos,e->origenCono)<2.6f && std::abs(Diferencia(e->angulo,e->anguloCono))<0.055f)return;
        e->rayos->Clear();
        const int divisiones=18;
        for(int n=0;n<=divisiones;++n)e->rayos->Add(-e->semiangulo+2*e->semiangulo*n/divisiones);
        RayosVertices(e,mapaGeo->limites);
        for(const auto& s:mapaGeo->solidos)if(s.vista)RayosVertices(e,s.poligono);
        e->rayos->Sort();
        e->puntosCono=e->rayos->Count+1;
        if(e->cono->Length<e->puntosCono) {
            e->cono=gcnew array<PointF>(e->puntosCono+32);
            e->conoPantalla=gcnew array<PointF>(e->cono->Length);
        }
        SigiloGeo::Punto o=Geo(e->pos);
        e->cono[0]=e->pos;
        for(int i=0;i<e->rayos->Count;++i) {
            float a=e->angulo+e->rayos[i];
            SigiloGeo::Punto d={std::cos(a)*e->alcance,std::sin(a)*e->alcance};
            e->cono[i+1]=Dibujo(o+d*mapaGeo->Rayo(o,o+d,false));
        }
        e->origenCono=e->pos;e->anguloCono=e->angulo;
    }
    void Cono(Graphics^ g,Enemigo^ e) {
        ArmarCono(e);
        for(int i=0;i<e->puntosCono;++i)e->conoPantalla[i]=Pantalla(e->cono[i]);
        PointF fin=e->conoPantalla[e->puntosCono-1];
        for(int i=e->puntosCono;i<e->conoPantalla->Length;++i)e->conoPantalla[i]=fin;
        pincel->Color=e->modo==ModoEnemigo::Patrulla?Color::FromArgb(43,245,205,80):
                       e->modo==ModoEnemigo::Persigue?Color::FromArgb(60,242,63,68):Color::FromArgb(53,238,142,55);
        g->FillPolygon(pincel,e->conoPantalla);
    }
    void Sprite(Graphics^ g,array<Bitmap^>^ hoja,PointF pos,int dir,bool mueve,float fase) {
        Bitmap^ cuadro=hoja[dir*16+(mueve?static_cast<int>(fase)%16:0)];
        PointF p=Pantalla(pos);
        g->DrawImageUnscaled(cuadro,static_cast<int>(std::round(p.X-cuadro->Width/2.0f)),
                            static_cast<int>(std::round(p.Y-cuadro->Height*235.0f/256.0f)));
    }
    void DibujarActor(Graphics^ g,int clase,Object^ raw) {
        if(clase==0) {
            PointF p(x,y),q=Pantalla(p);
            if(atacanteFinal!=nullptr) {
                RebelionGranja::dibujarCaida(g,caidaBola,q.X,q.Y,82.0f,direccion==3);
                return;
            }
            if(agachado) {
                bool cubierto=piso==Piso::Suelo && Cobertura(p)!=nullptr;
                pincel->Color=cubierto?Color::FromArgb(160,58,220,117):Color::FromArgb(95,195,206,203);
                g->FillEllipse(pincel,q.X-16,q.Y-4,32.0f,9.0f);
            }
            if(vidaInvulnerable<=0||static_cast<int>(tiempo*12)%2==0)Sprite(g,bola,p,direccion,jugadorMoviendo,jugadorAnimacion);
        } else if(clase==1)Sprite(g,boxer,PointF(boxerX,boxerY),boxerDireccion,boxerMoviendo,boxerAnimacion);
        else if(clase==2) {
            Enemigo^ e=safe_cast<Enemigo^>(raw);
            int dir=Direccion(std::cos(e->angulo),std::sin(e->angulo));
            Sprite(g,e->perro?perro:guardia,e->pos,dir,e->moviendo,e->animacion);
            if(e->sospecha>0.2f) {
                PointF q=Pantalla(e->pos);pincel->Color=Color::FromArgb(215,225,52,56);
                g->FillRectangle(pincel,q.X-25,q.Y-(e->perro?87:111),50*Limitar(e->sospecha,0,1),5.0f);
            }
        } else if(clase==4)Sprite(g,napoleon,posNapoleon,2,false,0);
    }
    void DibujarJuego(Graphics^ g) {
        g->InterpolationMode=InterpolationMode::NearestNeighbor;
        g->CompositingMode=CompositingMode::SourceCopy;
        camaraPixelX=static_cast<int>(std::round(cameraX*2));camaraPixelY=static_cast<int>(std::round(cameraY*2));
        g->DrawImage(mapa,System::Drawing::Rectangle(0,0,1280,720),System::Drawing::Rectangle(camaraPixelX,camaraPixelY,1280,720),GraphicsUnit::Pixel);
        g->CompositingMode=CompositingMode::SourceOver;
        if(atacanteFinal==nullptr)
            for each(Enemigo^ e in enemigos)if(e->activo && Visible(e->pos,e->alcance))Cono(g,e);
        orden->Clear();
        for each(ElementoDibujo^ item in elementos) {
            if(item->clase==3) {
                Capa^ c=safe_cast<Capa^>(item->objeto);
                PointF p=Pantalla(PointF(c->x,c->y));
                if(p.X>=1280||p.Y>=720||p.X+c->imagen->Width<=0||p.Y+c->imagen->Height<=0)continue;
                item->y=c->frenteY;
            } else if(item->clase==2) {
                Enemigo^ e=safe_cast<Enemigo^>(item->objeto);
                if(!e->activo || !Visible(e->pos,75))continue;
                item->y=e->pos.Y;
            } else if(item->clase==0)item->y=piso==Piso::Suelo?y:Math::Max(y,278.0f);
            else if(item->clase==1) {
                if(!Visible(PointF(boxerX,boxerY),86))continue;
                item->y=boxerY;
            } else {
                if(etapa!=Etapa::Guardias || !Visible(posNapoleon,78))continue;
                item->y=posNapoleon.Y;
            }
            orden->Add(item);
        }
        orden->Sort();
        for each(ElementoDibujo^ item in orden) {
            if(item->clase==3) {
                Capa^ c=safe_cast<Capa^>(item->objeto);PointF p=Pantalla(PointF(c->x,c->y));
                g->DrawImageUnscaled(c->imagen,static_cast<int>(p.X),static_cast<int>(p.Y));
            } else DibujarActor(g,item->clase,item->objeto);
        }
        if(ondaRuido>0) {
            PointF p=Pantalla(PointF(ruidoX,ruidoY));float radio=(1-ondaRuido/0.8f)*ruidoRadio*2.0f;
            trazo->Color=Color::FromArgb(static_cast<int>(ondaRuido*170),255,122,75);trazo->Width=2;
            g->DrawEllipse(trazo,p.X-radio,p.Y-radio,radio*2,radio*2);
        }
        if(disparoVisual>0) {
            trazo->Color=Color::FromArgb(225,255,225,160);trazo->Width=3;
            g->DrawLine(trazo,Pantalla(PointF(disparoX,disparoY)),Pantalla(disparoDestino));
        }
        if(atacanteFinal!=nullptr) {
            String^ causa=atacanteFinal->perro?"Los perros alcanzaron a Bola de Nieve.":"Los guardias alcanzaron a Bola de Nieve cuando iba con Boxer.";
            RebelionGranja::dibujarDerrota(g,1280,720,causa,Color::FromArgb(16,22,28));
        } else {
            if(debug)DibujarDebug(g);
            DibujarHUD(g);
        }
    }
    void Borde(Graphics^ g,const SigiloGeo::Poligono& poligono,Color color) {
        array<PointF>^ p=gcnew array<PointF>(static_cast<int>(poligono.puntos.size()));
        for(int i=0;i<p->Length;++i)p[i]=Pantalla(Dibujo(poligono.puntos[i]));
        trazo->Color=color;trazo->Width=2;g->DrawPolygon(trazo,p);
    }
    void Huella(Graphics^ g,PointF mundo,float radio,Color color) {
        PointF p=Pantalla(mundo);float r=radio*2;
        trazo->Color=color;trazo->Width=2;
        g->DrawEllipse(trazo,p.X-r,p.Y-r,r*2,r*2);
    }
    void TrazarCamino(Graphics^ g,PointF origen,List<PointF>^ camino,int indice,Color color) {
        trazo->Color=color;trazo->Width=2;
        for(int i=indice;i<camino->Count;++i) {
            g->DrawLine(trazo,Pantalla(origen),Pantalla(camino[i]));origen=camino[i];
        }
    }
    void DibujarDebug(Graphics^ g) {
        Borde(g,mapaGeo->limites,Color::FromArgb(190,200,195,235));
        for(const auto& o:mapaGeo->solidos)Borde(g,o.poligono,o.vista?Color::FromArgb(200,255,73,67):Color::FromArgb(215,252,134,56));
        for each(Zona^ z in escondites) {
            array<PointF>^ p=gcnew array<PointF>(z->puntos->Count);
            for(int i=0;i<p->Length;++i)p[i]=Pantalla(z->puntos[i]);
            trazo->Color=Color::FromArgb(190,50,240,110);trazo->Width=2;g->DrawPolygon(trazo,p);
        }
        Borde(g,*escalera,Color::Gold);Borde(g,*altillo,Color::Gold);
        Huella(g,PointF(x,y),radioJugador,Color::White);
        if(etapa==Etapa::Guardias) {
            Huella(g,PointF(boxerX,boxerY),radioBoxer,Color::LightSkyBlue);
            TrazarCamino(g,PointF(boxerX,boxerY),boxerCamino,boxerIndiceCamino,Color::LightSkyBlue);
        }
        for each(Enemigo^ e in enemigos)if(e->activo) {
            Huella(g,e->pos,e->radio,Color::PowderBlue);
            TrazarCamino(g,e->pos,e->camino,e->indiceCamino,Color::PowderBlue);
        }
        Caja(g,System::Drawing::Rectangle(22,131,720,32),Color::FromArgb(183,9,15,27));
        String^ nivel=piso==Piso::Suelo?"Suelo":piso==Piso::Altillo?"Altillo":"Escalera";
        Texto(g,"F3   Sólidos · Cercas · Cobertura · Escalera · Rutas   |   "+nivel,34,137,11,Color::White,true);
    }
    void Caja(Graphics^ g,System::Drawing::Rectangle r,Color fondo) {pincel->Color=fondo;g->FillRectangle(pincel,r);}
    void Texto(Graphics^ g,String^ s,float px,float py,int tam,Color color,bool negrita) {
        pincel->Color=color;g->DrawString(s,Fuente(tam,negrita),pincel,px,py);
    }

    void DibujarHUD(Graphics^ g) {
        Caja(g,System::Drawing::Rectangle(22,20,780,106),Color::FromArgb(185,9,15,27));
        String^ objetivo=etapa==Etapa::Perros?"Evita a los cuatro perros. Encuentra a Boxer.":
                          "Avanza con Boxer. Evita a los dos guardias y llega a Napoleón.";
        Texto(g,objetivo,42,35,16,Color::White,true);
        Texto(g,"Vida: "+vida.ToString()+"/"+RebelionGranja::ParametrosJuego::Valor(RebelionGranja::AjusteJuego::VidasSigilo)
            +"   •   C agacharse   •   Shift correr   •   M micrófono",42,71,14,Color::FromArgb(225,220,230,238),false);
        if(microHabilitado) {
            Caja(g,System::Drawing::Rectangle(950,20,290,74),Color::FromArgb(185,9,15,27));
            Texto(g,"MICRÓFONO ACTIVO",971,27,13,Color::FromArgb(255,232,188,100),true);
            Caja(g,System::Drawing::Rectangle(972,61,240,8),Color::FromArgb(100,210,210,210));
            Caja(g,System::Drawing::Rectangle(972,61,Convert::ToInt32(240*Limitar(microNivel/(microUmbral*3),0,1)),8),Color::FromArgb(255,235,77,66));
        } else if(microAviso>0)Texto(g,"Micrófono no disponible",952,27,13,Color::White,false);
        else Texto(g,"M: activar micrófono",984,27,13,Color::White,false);
        if(medidorVision>0.1f) {
            Caja(g,System::Drawing::Rectangle(490,665,300,13),Color::FromArgb(170,0,0,0));
            Caja(g,System::Drawing::Rectangle(492,667,Convert::ToInt32(296*Limitar(medidorVision,0,1)),9),Color::FromArgb(245,225,60,65));
            Texto(g,"TE ESTÁN VIENDO",547,637,13,Color::White,true);
        }
    }
    void Presentar(Graphics^ pantalla) {
        int w=ClientSize.Width,h=ClientSize.Height;
        if(w<=0 || h<=0)return;
        float escala=Math::Min(w/1280.0f,h/720.0f);
        int ancho=static_cast<int>(std::round(1280*escala)),alto=static_cast<int>(std::round(720*escala));
        int izquierda=(w-ancho)/2,arriba=(h-alto)/2;
        BITMAPINFO formato={};
        formato.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
        formato.bmiHeader.biWidth=1280;formato.bmiHeader.biHeight=-720;
        formato.bmiHeader.biPlanes=1;formato.bmiHeader.biBitCount=32;formato.bmiHeader.biCompression=BI_RGB;
        IntPtr dc=pantalla->GetHdc();
        HDC hdc=static_cast<HDC>(dc.ToPointer());
        if(izquierda>0)PatBlt(hdc,0,0,izquierda,h,BLACKNESS);
        if(w>izquierda+ancho)PatBlt(hdc,izquierda+ancho,0,w-izquierda-ancho,h,BLACKNESS);
        if(arriba>0)PatBlt(hdc,0,0,w,arriba,BLACKNESS);
        if(h>arriba+alto)PatBlt(hdc,0,arriba+alto,w,h-arriba-alto,BLACKNESS);
        SetStretchBltMode(hdc,COLORONCOLOR);
        int copiado=StretchDIBits(hdc,izquierda,arriba,ancho,alto,0,0,1280,720,pixeles,&formato,DIB_RGB_COLORS,SRCCOPY);
        pantalla->ReleaseHdc(dc);
        if(copiado==0 || copiado==GDI_ERROR)
            pantalla->DrawImage(lienzo,System::Drawing::Rectangle(izquierda,arriba,ancho,alto));
    }
    void Pintar(Object^,PaintEventArgs^ e) {
        if(!lienzoValido){DibujarLienzo();lienzoValido=true;}
        Presentar(e->Graphics);
    }
    void DibujarLienzo() {
        DibujarContenido();
        if(pausa) {
            Caja(lienzoG,System::Drawing::Rectangle(0,0,1280,720),Color::FromArgb(170,0,0,0));
            Texto(lienzoG,"PAUSA",565,295,35,Color::White,true);
            Texto(lienzoG,"Esc para continuar   ·   Q para volver al menú",389,355,17,Color::White,false);
        }
    }
    void DibujarContenido() {
        Graphics^ g=lienzoG;
        if(!cargado) {
            g->Clear(Color::Black);
            Texto(g,"No se pudieron cargar los recursos: "+errorCarga,40,250,18,Color::White,false);
            return;
        }
        if(escena!=nullptr) {
            escena->gif->SelectActiveFrame(FrameDimension::Time,Math::Max(0,escena->indice));
            g->InterpolationMode=InterpolationMode::Bilinear;
            g->DrawImage(escena->gif,System::Drawing::Rectangle(0,0,1280,720));
            return;
        }

        if(etapa==Etapa::Menu) {
            g->InterpolationMode=InterpolationMode::Bilinear;
            g->DrawImage(mapa,System::Drawing::Rectangle(0,0,1280,720),System::Drawing::Rectangle(50,150,2550,1434),GraphicsUnit::Pixel);
            Caja(g,System::Drawing::Rectangle(0,0,1280,720),Color::FromArgb(160,3,8,17));
            Texto(g,"EL REGRESO DE BOLA DE NIEVE",205,172,38,Color::FromArgb(255,247,227,185),true);
            Texto(g,"Nivel de sigilo 2.5D · Rebelión en la granja",310,239,20,Color::White,false);
            Texto(g,"Cuatro perros vigilan el camino. Boxer te espera en la granja.",272,302,18,Color::White,false);
            Texto(g,"Muévete con WASD o flechas. C para ocultarte; Shift para correr.",261,340,17,Color::White,false);
            Texto(g,"La escalera se sube caminando. M activa la detección local del micrófono.",231,375,17,Color::White,false);
            Texto(g,"ENTER  ·  COMENZAR",473,480,24,Color::FromArgb(255,255,207,110),true);
            Texto(g,"P  ·  Siguiente cinemática",530,531,14,Color::Gainsboro,false);
            return;
        }
        if(etapa==Etapa::Completo || etapa==Etapa::Duelo) {
            duelo->Pintar(g,debug,false);
            return;
        }
        DibujarJuego(g);
    }
    static void LiberarHoja(array<Bitmap^>^ hoja) {
        if(hoja!=nullptr)for each(Bitmap^ cuadro in hoja)if(cuadro!=nullptr)delete cuadro;
    }
    static void LiberarEscena(Escena^ a) {
        if(a==nullptr)return;
        delete a->gif;
    }

public:
    property bool PildoraRecibida { bool get() { return pildoraRecibida; } }
    property bool Derrotado {
        bool get() { return atacanteFinal!=nullptr || (duelo!=nullptr && etapa==Etapa::Duelo && duelo->Derrotado()); }
    }
    property Etapa EstadoActual { Etapa get() { return etapa; } }
    void AlMostrar(Object^,EventArgs^) {if(cargado)SincronizarNivel();}
    FrmSigilo(int tramo,Action<int>^ guardar) {
        Text="Nivel sigilo - Rebelión en la granja";WindowState=FormWindowState::Maximized;
        FormBorderStyle=System::Windows::Forms::FormBorderStyle::None;KeyPreview=true;
        BackColor=Color::Black;
        SetStyle(ControlStyles::AllPaintingInWmPaint|ControlStyles::UserPaint|ControlStyles::Opaque,true);
        ResizeRedraw=true;
        pixeles=new unsigned char[1280*720*4]{};
        lienzo=gcnew Bitmap(1280,720,1280*4,PixelFormat::Format32bppPArgb,IntPtr(pixeles));
        lienzoG=Graphics::FromImage(lienzo);
        lienzoG->SmoothingMode=SmoothingMode::None;
        lienzoG->PixelOffsetMode=PixelOffsetMode::HighSpeed;
        lienzoG->CompositingQuality=CompositingQuality::HighSpeed;
        micro=new MicProbe();
        tramoGuardado=tramo;guardarTramo=guardar;
        try {
            Cargar();
            if(tramo==1){etapa=Etapa::Guardias;Restablecer(true);vidaInvulnerable=0;}
            else if(tramo>=2) {
                pildoraRecibida=true;
                etapa=tramo==3?Etapa::Completo:Etapa::Duelo;
                duelo->Inicio(true);
                if(tramo==3)duelo->MostrarCreditos();
            } else etapa=Etapa::Perros;
        } catch(Exception^ ex){errorCarga=ex->Message;cargado=false;}
        Shown+=gcnew EventHandler(this,&FrmSigilo::AlMostrar);

        reloj=gcnew Timer();reloj->Interval=16;reloj->Tick+=gcnew EventHandler(this,&FrmSigilo::Tick);
        Paint+=gcnew PaintEventHandler(this,&FrmSigilo::Pintar);
        KeyDown+=gcnew KeyEventHandler(this,&FrmSigilo::TeclaAbajo);
        KeyUp+=gcnew KeyEventHandler(this,&FrmSigilo::TeclaArriba);
        Deactivate+=gcnew EventHandler(this,&FrmSigilo::PerderFoco);
        resolucionReloj=timeBeginPeriod(1)==TIMERR_NOERROR;
        reloj->Start();
    }
    ~FrmSigilo() {
        RebelionGranja::Sonido::detener();
        if(reloj!=nullptr){reloj->Stop();delete reloj;}
        if(resolucionReloj)timeEndPeriod(1);
        if(duelo!=nullptr)delete duelo;
        LiberarEscena(reencuentro);LiberarEscena(muerte);
        delete caidaBola;
        if(sonidoDisparo!=nullptr)delete sonidoDisparo;
        if(sonidoPerro!=nullptr)delete sonidoPerro;
        delete micro;delete rutasPerros;delete rutasGuardias;delete rutasBoxer;delete mapaGeo;delete escalera;delete altillo;
        for each(ElementoDibujo^ item in elementos)if(item->clase==3)delete safe_cast<Capa^>(item->objeto)->imagen;
        LiberarHoja(bola);LiberarHoja(perro);LiberarHoja(guardia);LiberarHoja(napoleon);LiberarHoja(boxer);
        if(mapa!=nullptr)delete mapa;
        for each(System::Drawing::Font^ f in fuentes)if(f!=nullptr)delete f;
        delete pincel;delete trazo;delete lienzoG;delete lienzo;delete[] pixeles;
    }
};
}
