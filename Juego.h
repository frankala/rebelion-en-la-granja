#pragma once
#include <vector>
// SI TE PREGUNTAN: Juego es el controlador. No conoce el Panel.
// Lee los CSV, crea al jugador, los animales de los corrales, las ratas y el cuervo.
// llaves[5] y abiertas[5] son los 5 colores. El jugador es el puntero cerdo.
//
// Si te dicen "busca la logica", di estas funciones:
//   cargar            lee datos\ y arma escenas, animales, rutas y ratas
//   bloqueado         la huella contra cercas, portones cerrados y el borde
//   interactuar       la tecla E: rata, cuervo, porton, escalera, puerta, atril
//   abrirConCuervo    abre todos los corrales cuya llave ya tienes.
//   actualizarAnimales mueve el grupo aunque tu cambies de escena
//   mover             la logica corre cada 30 ms; el dibujo va mas seguido
//   dibujar           fondo ya pintado, camara, y encima los que se mueven
// El nivel termina en el atril cuando todos los animales estan en Esperar.
#include <string>
#include <fstream>
#include <cstdlib>
#include <cstdio>
#include <cmath>
#include <ctime>
#include "Sonido.h"
#include <msclr/marshal_cppstd.h>
#include <msclr/gcroot.h>
#include "Cerdo.h"
#include "Animal.h"
#include "Rata.h"
#include "Cuervo.h"
#include "Accion64.h"
#include "Boxer.h"
#include "Humano.h"
#include "Granjero.h"
#include "Proyectil.h"
#include "PantallaDerrota.h"
#include "DialogoVnai.h"
using namespace std;
using namespace System::Drawing::Drawing2D;
using namespace System::Drawing::Imaging;

enum class CausaCaida { Ninguna, Golpe, Botella, Jones, Perros, Napoleon };
//HAMP Explica: una pieza del mapa. No es un personaje.
// Profundidad -1 se pinta debajo (paja). -2 es choque invisible (escalera).
struct Pieza
{
	string grupo;
	string nombre;
	string archivo;
	int x, y, ancho, alto;
	int profundidad;
	int colX, colY, colAncho, colAlto;
	int puerta;
};

struct Escena
{
	string id;
	string nombre;
	string fondo;
	int minX, minY, maxX, maxY;
	int spawnX, spawnY;
	vector<Pieza> piezas;
};

struct Conexion
{
	string desde;
	string id;
	int x, y, ancho, alto;
	string destino;
	int spawnX, spawnY;
	string etiqueta;
};

struct Transicion
{
	string id;
	string desde;
	string destino;
	vector<PuntoRuta> salida;
	vector<PuntoRuta> entrada;
};

//HAMP Explica: Libre, alinear, subir o bajar, cambiar de escena y salir al otro piso.
enum EstadoPaso { Libre, Alinear, Subir, Bajar, CambiarEscena, SalirEscalera };

struct Capa
{
	int profundidad;
	int tipo;
	int indice;
};

//HAMP Explica: la cerca ya queda al tamano del mapa.
// Cada tick solo la copia, no la vuelve a escalar.
struct CachePieza
{
	msclr::gcroot<Bitmap^> normal;
	msclr::gcroot<Bitmap^> abierto;
};

struct CacheEscena
{
	string id;
	vector<CachePieza> piezas;
};

struct Efecto
{
	float x, y;
	int hasta;
	int tipo;
};

struct PngGuardado
{
	string nombre;
	msclr::gcroot<Bitmap^> bmp;
};

struct CeldaGuardada
{
	string clave;
	msclr::gcroot<Bitmap^> bmp;
};

//HAMP Explica: Juego crea, mueve, choca, borra y dibuja. No conoce el Panel.
struct TiroN
{
	int tipo;
	int x, y;
	int dx, dy;
	int dueno;
	bool vivo;
	ReproductorAccion anim;
};

struct ActorN
{
	int clase;
	int x, y;
	int casaX, casaY;
	int vida, vidaMax;
	int modo;
	int reloj;
	int mira;
	int invul;
	int marca;
	bool activo;
	ReproductorAccion anim;
};

class Juego
{
private:
	string carpeta;
	string error;
	bool listo;
	vector<Escena> escenas;
	vector<Conexion> conexiones;
	vector<Transicion> transiciones;
	vector<Animal*> animales;
	vector<Rata*> ratas;
	Cerdo* cerdo;
	Cuervo* cuervo;
	string escenaId;
	bool llaves[5];
	bool abiertas[5];
	bool terminado;
	bool pedirEspera;
	bool pedirCuervo;
	int tipoCuervo;
	bool debug;
	bool editor;
	bool arrastrando;
	bool grupoCompleto;
	bool forzarCamara;
	bool vistaLista;
	bool cambioHecho;
	int fundidoTicks;
	EstadoPaso estadoPaso;
	int indicePaso;
	int transicionUsada;
	string aviso;
	int fase;
	bool vozRataHecha;
	bool vozCorral[5];
	bool vozCuervoHecha;
	bool grupoOk[4];
	bool grupoVoz[4];
	int grupoHabla;
	bool esperandoTexto;
	bool pedirPlan;
	bool pedirDuelo;
	bool planYa;
	bool dueloYa;
	bool usoIaReal;
	int respuestasRelevantes[4] = {};
	string ultimaRespuestaRelevante[4];
	int respuestasPendientes[4] = {};
	string vozPendiente;
	string fxPendiente;
	int objetivoN2;
	int salud;
	int saludEnemigo;
	int herraduras;
	int balaViva;
	int balaX, balaY, balaDx, balaDy;
	int anchoMundo;
	int altoMundo;
	bool enJones;
	int pisoJones;
	int relojCombate;
	bool derrota;
	CausaCaida causaCaida = CausaCaida::Ninguna;
	bool victoria;
	Boxer* boxer;
	Granjero* granjero;
	vector<Humano*> humanos;
	vector<Proyectil*> proyectiles;
	vector<Efecto> efectos;
	vector<PngGuardado> pngs;
	vector<CeldaGuardada> celdas;
	string carpetaAssets;
	int accesoX, accesoY, accesoAncho, accesoAlto;
	int pildoraJonesX = 0, pildoraJonesY = 0;
	bool vioHuellas;
	bool vioSacos;
	bool ambienteBoxer;
	bool ambienteNapoleon;
	bool llaveroEntregado;
	ActorN act[16];
	static const int capacidadTiros = 16;
	TiroN tiro[capacidadTiros];
	int nAct;
	int vidaJugador;
	int vidaJefe;
	static constexpr int napoleonFinalX = 2010;
	static constexpr int alturaBalaFinal = 115;
	static constexpr int cuervoFinalX = 1640;
	static constexpr int cuervoFinalY = 526;
	struct PerroFinal
	{
		int x, y, avisoMs, animMs;
		bool activo;
	};
	PerroFinal perrosFinal[3] = {};
	int napoleonFinalY, sentidoNapoleon;
	int relojTiroFinal, relojPerrosFinal, cantidadPerrosFinal;
	int origenEmbestidaX, origenEmbestidaY, metaEmbestidaX;
	int tramoEmbestida = 0;
	int cargaFinalMs = 0;
	bool qFinalAbajo = false;
	bool impactoEmbestidaFinal;
	int faseJefe;
	int ckX, ckY;
	int refugioX, refugioY;
	int invulJugador;
	int pulsoE;
	static constexpr int cantidadMandamientos = 8;
	int panelRegla;
	int eleccionFinal;
	int golpeEmbestida;
	bool protagonistaBola;
	bool tieneLlavero;
	bool almacenAbierto;
	bool jonesVencido;
	bool vioMuerteBoxer;
	bool herraduraSuelo;
	bool pildoraHallada;
	bool pestilloAbierto;
	bool muralVisto;
	int cargaGolpe;
	bool tieneCarga;
	bool cargaUsada;
	bool guardiaRota;
	bool n2completo;
	bool n3completo;
	bool cineVisto[12];
	bool esperaCine;
	bool granjaPedida;
	bool dueloPedido;
	bool votoPedido;
	string cortePedido;
	string escenaTrasCorte;
	ReproductorAccion accionBoxer;
	ReproductorAccion efectoTiro;
	msclr::gcroot<Bitmap^> mapaDirecto;
	vector<string> cacheRuta;
	vector<msclr::gcroot<Bitmap^> > cacheHoja;
	int ritmoEnemigo;
	int invulnerable;
	int pasoFx;
	bool jonesYaDisparo;
	int preTiro;
	int esperaVictoria;
	int checkpointX, checkpointY;
	int golpesDuelo;
	bool finNivel;
	int esperaPlan;
	int enojoG[4];
	int miedoG[4];
	int dudaG[4];
	int entendeG[4];
	int poseCelda[4];
	int poseTicks[4];
	int anclaX[16];
	int anclaY[16];
	bool anclasListas;
	msclr::gcroot<Bitmap^> emocionHoja[4];
	Cerdo* cazador;
	Cerdo* jonesNpc;
	Cerdo* napoleonNpc;
	Cerdo* secuaz1;
	Cerdo* secuaz2;
	msclr::gcroot<Bitmap^> fondoCabana;
	msclr::gcroot<Bitmap^> fondoDuelo;
	msclr::gcroot<Bitmap^> atlasBola;
	msclr::gcroot<Bitmap^> atlasNapoleon;
	msclr::gcroot<Bitmap^> atlasJones;
	msclr::gcroot<Bitmap^> atlasCazador;
	float camara;
	float camaraAntes;
	float alfaDibujo;
	int acumuladoMs;
	bool cortarCamara;
	int firmaFondo;
	string fondoCocidoId;
	float escala;
	float offsetX;
	float anchoVisible;
	float centroEditor;
	Pieza* elegida;
	int ultimoRatonX;
	int ultimoRatonY;

	msclr::gcroot<Bitmap^> bmpFondoCorrales;
	msclr::gcroot<Bitmap^> bmpFondoAltillo;
	msclr::gcroot<Bitmap^> bmpFondoPodio;
	msclr::gcroot<Bitmap^> bmpPaja;
	msclr::gcroot<Bitmap^> bmpCercaH;
	msclr::gcroot<Bitmap^> bmpCercaL;
	msclr::gcroot<Bitmap^> bmpPortonCerrado;
	msclr::gcroot<Bitmap^> bmpPortonAbierto;
	msclr::gcroot<Bitmap^> bmpEscondite;
	msclr::gcroot<Bitmap^> bmpBanco;
	msclr::gcroot<Bitmap^> bmpTarima;
	msclr::gcroot<Bitmap^> bmpCerdo;
	msclr::gcroot<Bitmap^> bmpBoxer;
	msclr::gcroot<Bitmap^> bmpOveja;
	msclr::gcroot<Bitmap^> bmpVaca;
	msclr::gcroot<Bitmap^> bmpGallina;
	msclr::gcroot<Bitmap^> bmpViejo;
	msclr::gcroot<Bitmap^> bmpCuervo;
	msclr::gcroot<Bitmap^> bmpRatas;
	msclr::gcroot<Bitmap^> atlasViejo;
	msclr::gcroot<Bitmap^> atlasCerdo;
	msclr::gcroot<Bitmap^> atlasBoxer;
	msclr::gcroot<Bitmap^> atlasOveja;
	msclr::gcroot<Bitmap^> atlasVaca;
	msclr::gcroot<Bitmap^> atlasGallina;
	msclr::gcroot<Bitmap^> atlasCuervo;
	msclr::gcroot<Bitmap^> atlasRata[5];
	msclr::gcroot<Bitmap^> lienzo;
	msclr::gcroot<Bitmap^> fondoCocido;
	msclr::gcroot<Bitmap^> fondoRapidoCorrales;
	msclr::gcroot<Bitmap^> fondoRapidoAltillo;
	msclr::gcroot<Bitmap^> fondoRapidoPodio;
	msclr::gcroot<Bitmap^> fondoRapidoJones1;
	msclr::gcroot<Bitmap^> fondoRapidoJones2;
	msclr::gcroot<Font^> fuenteHudJones;
	vector<CacheEscena> capasListas;

	static int aEntero(const string& s) { return atoi(s.c_str()); }
	static float aFlotante(const string& s) { return (float)atof(s.c_str()); }

	static string unir(const string& a, const string& b)
	{
		if (a.size() == 0) return b;
		char ult = a[a.size() - 1];
		if (ult == '\\' || ult == '/') return a + b;
		return a + "\\" + b;
	}

	static vector<string> columnas(const string& linea)
	{
		vector<string> salida;
		string cur;
		for (int i = 0; i < (int)linea.size(); i++)
		{
			if (linea[i] == ';')
			{
				salida.push_back(cur);
				cur = "";
			}
			else if (linea[i] != '\r') cur += linea[i];
		}
		salida.push_back(cur);
		return salida;
	}

	bool leerLineas(const string& ruta, vector<string>& lineas)
	{
		ifstream in(ruta.c_str());
		if (!in)
		{
			error = "No se pudo abrir " + ruta;
			return false;
		}
		string linea;
		while (getline(in, linea)) lineas.push_back(linea);
		return true;
	}

	Escena* buscarEscena(const string& id)
	{
		for (int i = 0; i < (int)escenas.size(); i++)
			if (escenas[i].id == id) return &escenas[i];
		return NULL;
	}

	Transicion* buscarTransicion(const string& id)
	{
		for (int i = 0; i < (int)transiciones.size(); i++)
			if (transiciones[i].id == id) return &transiciones[i];
		return NULL;
	}

	Animal* buscarAnimal(int id)
	{
		for (int i = 0; i < (int)animales.size(); i++)
			if (animales[i]->getId() == id) return animales[i];
		return NULL;
	}

	bool cargarPiezas(Escena& escena)
	{
		vector<string> lineas;
		if (!leerLineas(unir(unir(carpeta, "escenas"), escena.id + ".csv"), lineas)) return false;
		for (int i = 0; i < (int)lineas.size(); i++)
		{
			if (lineas[i].size() == 0 || lineas[i][0] == '#') continue;
			vector<string> c = columnas(lineas[i]);
			if (c.size() != 13)
			{
				error = "Pieza invalida en " + escena.id;
				return false;
			}
			Pieza p;
			p.grupo = c[0];
			p.nombre = c[1];
			p.archivo = c[2];
			p.x = aEntero(c[3]);
			p.y = aEntero(c[4]);
			p.ancho = aEntero(c[5]);
			p.alto = aEntero(c[6]);
			p.profundidad = aEntero(c[7]);
			p.colX = aEntero(c[8]);
			p.colY = aEntero(c[9]);
			p.colAncho = aEntero(c[10]);
			p.colAlto = aEntero(c[11]);
			p.puerta = aEntero(c[12]);
			escena.piezas.push_back(p);
		}
		return true;
	}

	bool cargar()
	{
		vector<string> lineas;
		if (!leerLineas(unir(carpeta, "escenas.csv"), lineas)) return false;
		for (int i = 0; i < (int)lineas.size(); i++)
		{
			if (lineas[i].size() == 0 || lineas[i][0] == '#') continue;
			vector<string> c = columnas(lineas[i]);
			if (c.size() != 9)
			{
				error = "Escena invalida";
				return false;
			}
			Escena e;
			e.id = c[0];
			e.nombre = c[1];
			e.fondo = c[2];
			e.minX = aEntero(c[3]);
			e.minY = aEntero(c[4]);
			e.maxX = aEntero(c[5]);
			e.maxY = aEntero(c[6]);
			e.spawnX = aEntero(c[7]);
			e.spawnY = aEntero(c[8]);
			if (!cargarPiezas(e)) return false;
			escenas.push_back(e);
		}

		lineas.clear();
		if (!leerLineas(unir(carpeta, "conexiones.csv"), lineas)) return false;
		for (int i = 0; i < (int)lineas.size(); i++)
		{
			if (lineas[i].size() == 0 || lineas[i][0] == '#') continue;
			vector<string> c = columnas(lineas[i]);
			if (c.size() != 10)
			{
				error = "Conexion invalida";
				return false;
			}
			Conexion n;
			n.desde = c[0];
			n.id = c[1];
			n.x = aEntero(c[2]);
			n.y = aEntero(c[3]);
			n.ancho = aEntero(c[4]);
			n.alto = aEntero(c[5]);
			n.destino = c[6];
			n.spawnX = aEntero(c[7]);
			n.spawnY = aEntero(c[8]);
			n.etiqueta = c[9];
			conexiones.push_back(n);
		}

		lineas.clear();
		if (!leerLineas(unir(carpeta, "transiciones.csv"), lineas)) return false;
		for (int i = 0; i < (int)lineas.size(); i++)
		{
			if (lineas[i].size() == 0 || lineas[i][0] == '#') continue;
			vector<string> c = columnas(lineas[i]);
			if (c.size() != 7)
			{
				error = "Transicion invalida";
				return false;
			}
			Transicion* t = buscarTransicion(c[0]);
			if (t == NULL)
			{
				Transicion nueva;
				nueva.id = c[0];
				nueva.desde = c[1];
				nueva.destino = c[2];
				transiciones.push_back(nueva);
				t = &transiciones[transiciones.size() - 1];
			}
			PuntoRuta p;
			p.x = aEntero(c[5]);
			p.y = aEntero(c[6]);
			if (c[3] == "entrada") t->entrada.push_back(p);
			else t->salida.push_back(p);
		}

		lineas.clear();
		if (!leerLineas(unir(carpeta, "animales.csv"), lineas)) return false;
		string adicionales = unir(carpeta, "animales_adicionales.csv");
		if (System::IO::File::Exists(gcnew System::String(adicionales.c_str()))
			&& !leerLineas(adicionales, lineas)) return false;
		for (int i = 0; i < (int)lineas.size(); i++)
		{
			if (lineas[i].size() == 0 || lineas[i][0] == '#') continue;
			vector<string> c = columnas(lineas[i]);
			if (c.size() != 13)
			{
				error = "Animal invalido";
				return false;
			}
			Animal* a = new Animal(aEntero(c[0]), c[1], aEntero(c[2]), aEntero(c[9]), aEntero(c[10]),
				aEntero(c[3]), aEntero(c[4]), aEntero(c[5]), aEntero(c[6]), aEntero(c[7]), aEntero(c[8]), aEntero(c[11]), aEntero(c[12]));
			animales.push_back(a);
		}

		lineas.clear();
		if (!leerLineas(unir(carpeta, "rutas.csv"), lineas)) return false;
		for (int i = 0; i < (int)lineas.size(); i++)
		{
			if (lineas[i].size() == 0 || lineas[i][0] == '#') continue;
			vector<string> c = columnas(lineas[i]);
			if (c.size() != 5) continue;
			Animal* a = buscarAnimal(aEntero(c[0]));
			if (a == NULL) continue;
			if (c[1] == "podio") a->agregarPodio(aEntero(c[3]), aEntero(c[4]));
			else a->agregarCorrales(aEntero(c[3]), aEntero(c[4]));
		}

		Transicion* puerta = buscarTransicion("ir_podio");
		if (puerta != NULL && puerta->salida.size() > 0)
		{
			vector<PuntoRuta> sal;
			sal.push_back(puerta->salida[puerta->salida.size() - 1]);
			for (int i = 0; i < (int)animales.size(); i++)
				animales[i]->fijarCruce(sal, puerta->entrada);
		}

		lineas.clear();
		if (!leerLineas(unir(carpeta, "ratas.csv"), lineas)) return false;
		for (int i = 0; i < (int)lineas.size(); i++)
		{
			if (lineas[i].size() == 0 || lineas[i][0] == '#') continue;
			vector<string> c = columnas(lineas[i]);
			if (c.size() != 11)
			{
				error = "Rata invalida";
				return false;
			}
			//HAMP Explica: el csv trae pixeles por segundo. Dividir entre 30
			// dejaba a la rata en 2 px por tick y se veia lenta.
			// Entre 8 el paso queda cerca de 8, unas cuatro veces mas rapido.
			int vel = aEntero(c[7]) / 8;
			if (vel < 6) vel = 6;
			int visible = (int)(aFlotante(c[8]) * 33.0f + 0.5f);
			int oculta = (int)(aFlotante(c[9]) * 33.0f + 0.5f);
			Rata* r = new Rata(aEntero(c[0]), aEntero(c[2]), aEntero(c[3]), aEntero(c[4]),
				aEntero(c[5]), aEntero(c[6]), vel, visible, oculta, aEntero(c[10]));
			ratas.push_back(r);
		}

		if (buscarEscena("corrales") == NULL)
		{
			error = "Falta la escena corrales";
			return false;
		}
		if (animales.size() < 11 || animales.size() > 16 || ratas.size() != 5)
		{
			error = "Se requieren de 11 a 16 animales y cinco ratas";
			return false;
		}
		return true;
	}

	bool chocaCaja(System::Drawing::Rectangle pies)
	{
		Escena* e = buscarEscena("altillo");
		if (e == NULL) return false;
		for (int i = 0; i < (int)e->piezas.size(); i++)
		{
			Pieza& p = e->piezas[i];
			if (p.nombre != "caja_saco") continue;
			if (p.colAncho <= 0 || p.colAlto <= 0) continue;
			System::Drawing::Rectangle caja(p.colX, p.colY, p.colAncho, p.colAlto);
			if (pies.IntersectsWith(caja)) return true;
		}
		return false;
	}

	bool bloqueado(System::Drawing::Rectangle pies, bool ignorarEscalera)
	{
		Escena* e = buscarEscena(escenaId);
		if (e == NULL) return true;
		if (pies.Left < e->minX || pies.Right > e->maxX || pies.Top < e->minY || pies.Bottom > e->maxY)
			return true;
		for (int i = 0; i < (int)e->piezas.size(); i++)
		{
			Pieza& p = e->piezas[i];
			if (p.colAncho <= 0 || p.colAlto <= 0) continue;
			if (p.puerta >= 0 && p.puerta < 5 && abiertas[p.puerta]) continue;
			if (ignorarEscalera && p.profundidad == -2) continue;
			//HAMP Explica: el riel del csv mide 14 px y el paso lo saltaba.
			// Se ensancha solo el lado fino, hasta cubrir el dibujo de la valla.
			int cx = p.colX;
			int cy = p.colY;
			int cw = p.colAncho;
			int ch = p.colAlto;
			if (ch <= 20 && cw > ch)
			{
				cy -= 10;
				ch += 20;
			}
			if (cw <= 20 && ch > cw)
			{
				cx -= 10;
				cw += 20;
			}
			System::Drawing::Rectangle choque(cx, cy, cw, ch);
			if (pies.IntersectsWith(choque)) return true;
		}
		return false;
	}

	void moverJugador(Direccion tecla)
	{
		int x0 = cerdo->getX();
		int y0 = cerdo->getY();
		cerdo->mover(tecla, anchoMundo, 720);
		int x1 = cerdo->getX();
		int y1 = cerdo->getY();
		cerdo->setX(x0);
		cerdo->setY(y0);
		if (x1 == x0 && y1 == y0) return;

		//HAMP Explica: el paso completo cruzaba la valla de un salto.
		// Se avanza de a 6 px y se frena en el ultimo punto libre.
		int dx = x1 - x0;
		int dy = y1 - y0;
		int dist = dx < 0 ? -dx : dx;
		int altoPaso = dy < 0 ? -dy : dy;
		if (altoPaso > dist) dist = altoPaso;
		int pasos = dist / 6;
		if (pasos < 1) pasos = 1;

		int x = x0;
		int y = y0;
		for (int i = 1; i <= pasos; i++)
		{
			int nx = x0 + dx * i / pasos;
			int ny = y0 + dy * i / pasos;
			cerdo->setX(nx);
			if (bloqueado(cerdo->getPies(), false)) cerdo->setX(x);
			else x = nx;
			cerdo->setY(ny);
			if (bloqueado(cerdo->getPies(), false)) cerdo->setY(y);
			else y = ny;
		}
	}

	void iniciarSecuencia(Transicion* t)
	{
		if (t == NULL || t->salida.size() == 0 || t->entrada.size() == 0) return;
		for (int i = 0; i < (int)transiciones.size(); i++)
			if (&transiciones[i] == t) transicionUsada = i;
		indicePaso = 0;
		estadoPaso = Alinear;
		cambioHecho = false;
		fundidoTicks = 0;
		aviso = t->id == "subir" || t->id == "bajar" ? "Subiendo o bajando la escalera." : "Cruzando la puerta.";
	}

	void avanzarSecuencia()
	{
		if (transicionUsada < 0 || transicionUsada >= (int)transiciones.size())
		{
			estadoPaso = Libre;
			return;
		}
		Transicion& t = transiciones[transicionUsada];

		if (estadoPaso == Alinear)
		{
			if (cerdo->caminarHacia(t.salida[0].x, t.salida[0].y))
			{
				estadoPaso = (t.id == "bajar" || t.id == "volver") ? Bajar : Subir;
				indicePaso = 1;
				if (indicePaso >= (int)t.salida.size())
				{
					estadoPaso = CambiarEscena;
					fundidoTicks = 10;
					cambioHecho = false;
				}
			}
			return;
		}

		if (estadoPaso == Subir || estadoPaso == Bajar)
		{
			if (indicePaso >= (int)t.salida.size())
			{
				estadoPaso = CambiarEscena;
				fundidoTicks = 10;
				cambioHecho = false;
				return;
			}
			if (cerdo->caminarHacia(t.salida[indicePaso].x, t.salida[indicePaso].y))
			{
				indicePaso++;
				if (indicePaso >= (int)t.salida.size())
				{
					estadoPaso = CambiarEscena;
					fundidoTicks = 10;
					cambioHecho = false;
				}
			}
			return;
		}

		//HAMP Explica: el fundido acompana el cambio. La caminata va antes y despues.
		if (estadoPaso == CambiarEscena)
		{
			fundidoTicks--;
			if (!cambioHecho && fundidoTicks <= 5)
			{
				escenaId = t.destino;
				cerdo->ponerPies(t.entrada[0].x, t.entrada[0].y);
				cerdo->anclar();
				forzarCamara = true;
				cortarCamara = true;
				cambioHecho = true;
				if (escenaId == "altillo")
				{
					for (int r = 0; r < (int)ratas.size(); r++) ratas[r]->despertar();
					aviso = "Las ratas salen de las cajas. Acercate y pulsa E.";
				}
				else if (escenaId == "podio") aviso = "Sala del podio. Puedes volver por la puerta.";
				else aviso = "Granero de los corrales.";
			}
			if (fundidoTicks <= 0)
			{
				estadoPaso = SalirEscalera;
				indicePaso = 1;
				if ((int)t.entrada.size() <= 1) estadoPaso = Libre;
			}
			return;
		}

		if (estadoPaso == SalirEscalera && t.id == "ir_podio")
		{
			//HAMP Explica: despues de cruzar, sube a la tarima y mira al publico.
			int metasX[3] = { 1100, 1440, 1440 };
			int metasY[3] = { 440, 400, 292 };
			int n = indicePaso - 1;
			if (n < 0) n = 0;
			if (n >= 3)
			{
				cerdo->mirarAbajo();
				estadoPaso = Libre;
				return;
			}
			if (cerdo->caminarHacia(metasX[n], metasY[n]))
			{
				indicePaso++;
				if (indicePaso - 1 >= 3)
				{
					cerdo->mirarAbajo();
					estadoPaso = Libre;
				}
			}
			return;
		}

		if (estadoPaso == SalirEscalera)
		{
			if (indicePaso >= (int)t.entrada.size())
			{
				estadoPaso = Libre;
				return;
			}
			if (cerdo->caminarHacia(t.entrada[indicePaso].x, t.entrada[indicePaso].y))
			{
				indicePaso++;
				if (indicePaso >= (int)t.entrada.size()) estadoPaso = Libre;
			}
		}
	}

	bool alguienEnUmbral(int puerta)
	{
		Escena* e = buscarEscena(escenaId);
		if (e != NULL)
		{
			for (int i = 0; i < (int)e->piezas.size(); i++)
			{
				Pieza& p = e->piezas[i];
				if (p.puerta != puerta) continue;
				System::Drawing::Rectangle choque(p.colX, p.colY, p.colAncho, p.colAlto);
				if (cerdo->getPies().IntersectsWith(choque)) return true;
			}
		}
		for (int i = 0; i < (int)animales.size(); i++)
		{
			if (animales[i]->getCorral() != puerta) continue;
			if (animales[i]->getEstado() == SalirCorral) return true;
			if (animales[i]->getEscena() == escenaId && animales[i]->getPies().IntersectsWith(umbral(puerta)))
				return true;
		}
		return false;
	}

	System::Drawing::Rectangle umbral(int puerta)
	{
		for (int s = 0; s < (int)escenas.size(); s++)
		{
			for (int i = 0; i < (int)escenas[s].piezas.size(); i++)
			{
				Pieza& p = escenas[s].piezas[i];
				if (p.puerta == puerta)
					return System::Drawing::Rectangle(p.colX, p.colY, p.colAncho, p.colAlto);
			}
		}
		return System::Drawing::Rectangle(0, 0, 0, 0);
	}

	Rata* rataCerca()
	{
		//HAMP Explica: las ratas caminan en el mismo plano que los corrales.
		// Si no se mira la escena, E recoge la llave sin subir al altillo.
		if (escenaId != "altillo") return NULL;
		for (int i = 0; i < (int)ratas.size(); i++)
			if (ratas[i]->cercaDe(cerdo->getPieX(), cerdo->getPieY())) return ratas[i];
		return NULL;
	}

	int puertaCerca()
	{
		int mejor = -1;
		int menor = 110 * 110;
		Escena* e = buscarEscena(escenaId);
		if (e == NULL) return -1;
		for (int i = 0; i < (int)e->piezas.size(); i++)
		{
			Pieza& p = e->piezas[i];
			if (p.puerta < 0) continue;
			int cx = p.colX + p.colAncho / 2;
			int cy = p.colY + p.colAlto / 2;
			int vx = cerdo->getPieX() - cx;
			int vy = cerdo->getPieY() - cy;
			int d = vx * vx + vy * vy;
			if (d < menor)
			{
				menor = d;
				mejor = p.puerta;
			}
		}
		return mejor;
	}

	bool atrilCerca()
	{
		if (escenaId != "podio") return false;
		Escena* e = buscarEscena("podio");
		if (e == NULL) return false;
		for (int i = 0; i < (int)e->piezas.size(); i++)
		{
			Pieza& p = e->piezas[i];
			if (p.nombre != "atril") continue;
			int px = cerdo->getPieX();
			int py = cerdo->getPieY();
			//HAMP Explica: parado encima de la tarima tambien puede hablar.
			if (px > p.x + 20 && px < p.x + p.ancho - 20 && py > p.y + 30 && py < p.y + p.alto + 36)
				return true;
			int cx = p.x + p.ancho / 2;
			int frente = p.y + p.alto + 35;
			if (py < p.y + p.alto + 8) return false;
			int vx = px - cx;
			int vy = py - frente;
			return vx * vx + vy * vy <= 160 * 160;
		}
		return false;
	}

	Conexion* conexionCerca()
	{
		int px = cerdo->getPieX();
		int py = cerdo->getPieY();
		for (int i = 0; i < (int)conexiones.size(); i++)
		{
			Conexion& c = conexiones[i];
			if (c.desde != escenaId) continue;
			//HAMP Explica: se usa el rectangulo del csv. Un circulo grande
			// alrededor de la puerta tapaba el porton de la gallina.
			int margen = 36;
			if (px >= c.x - margen && px < c.x + c.ancho + margen && py >= c.y - margen && py < c.y + c.alto + margen)
				return &c;
		}
		return NULL;
	}

	bool cuervoCerca()
	{
		if (cuervo == NULL || escenaId != "corrales") return false;
		return cuervo->cercaDe(cerdo->getPieX(), cerdo->getPieY());
	}

	//HAMP Explica: liberar es abrir el porton, no esperar a que llegue al podio.
	// Si ya salio y el porton se volvio a cerrar, tambien cuenta.
	string nombreVisible(int indice)
	{
		string nombre = animales[indice]->getNombre();
		int cual = 0;
		for (int i = 0; i <= indice; i++)
			if (animales[i]->getNombre() == nombre) cual++;
		if (nombre == "Gallina") return "gallina " + to_string(cual);
		if (nombre == "Oveja") return "oveja " + to_string(cual);
		if (nombre == "Cerdito") return "cerdito " + to_string(cual);
		if (nombre == "Vaca") return "vaca " + to_string(cual);
		if (nombre == "Caballo") return "caballo " + to_string(cual);
		return nombre;
	}

	bool animalYaLibre(Animal* animal)
	{
		int corral = animal->getCorral();
		if (corral >= 0 && corral < 5 && abiertas[corral]) return true;
		return animal->getEstado() != Encerrado;
	}

	// El cuervo orienta. No abre los candados: eso lo hace el jugador.
	void abrirConCuervo()
	{
		if (!vozCuervoHecha)
		{
			vozCuervoHecha = true;
			vozPendiente = "nivel1_voces/N1_05_CUERVO.wav";
			aviso = "Abre cada porton con su llave.";
		}
		else aviso = "Ya escuchaste al cuervo.";
		int cerrado = -1;
		for (int i = 0; i < 5; i++)
			if (!abiertas[i]) { cerrado = i; break; }
		if (getTotalLlaves() == 0) tipoCuervo = 2;
		else if (cerrado >= 0) tipoCuervo = 0;
		else tipoCuervo = 3;
	}

	void actualizarAnimales()
	{
		for (int i = 0; i < (int)animales.size(); i++)
		{
			if (animales[i]->getEstado() == SalirCorral)
				abiertas[animales[i]->getCorral()] = true;
		}

		for (int i = 0; i < (int)animales.size(); i++)
		{
			bool espera = false;
			if (animales[i]->enCamino())
			{
				for (int j = 0; j < (int)animales.size(); j++)
				{
					if (i == j) continue;
					if (!animales[j]->enCamino()) continue;
					if (animales[j]->getEscena() != animales[i]->getEscena()) continue;
					if (animales[j]->getId() > animales[i]->getId()) continue;
					int vx = animales[i]->getPieX() - animales[j]->getPieX();
					int vy = animales[i]->getPieY() - animales[j]->getPieY();
					if (vx * vx + vy * vy < 55 * 55) espera = true;
				}
			}
			animales[i]->avisarPuerta(abiertas[animales[i]->getCorral()]);
			animales[i]->setDetenido(espera);
			animales[i]->mover(Ninguno, 2880, 720);
		}
	}

	void calcularVista(int anchoPanel, int altoPanel)
	{
		if (anchoPanel < 1) anchoPanel = 1;
		if (altoPanel < 1) altoPanel = 1;
		float altoMapa = altoMundo > 0 ? (float)altoMundo : 720.0f;
		escala = altoPanel / altoMapa;
		if (escala < 0.1f) escala = 0.1f;
		float visible = anchoPanel / escala;
		float maximo = (float)anchoMundo - visible;
		if (maximo < 0) maximo = 0;
		float px = (float)cerdo->getPieX();
		if (enJones && boxer != NULL) px = (float)boxer->getPieX();
		float objetivo = camara;
		if (editor) objetivo = centroEditor - visible / 2.0f;
		else objetivo = px - visible / 2.0f;
		if (objetivo < 0) objetivo = 0;
		if (objetivo > maximo) objetivo = maximo;
		//HAMP Explica: la logica deja la camara en el personaje.
		// El dibujo la desliza entre este sitio y el anterior.
		camara = objetivo;
		anchoVisible = visible;
		if (camara < 0) camara = 0;
		if (camara > maximo) camara = maximo;
		if (!vistaLista || cortarCamara) camaraAntes = camara;
		cortarCamara = false;
		forzarCamara = false;
		vistaLista = true;
		offsetX = 0;
		if ((float)anchoMundo * escala < anchoPanel) offsetX = (anchoPanel - (float)anchoMundo * escala) / 2.0f;
	}

	Bitmap^ imagenPieza(const string& archivo)
	{
		if (archivo == "paja.png") return bmpPaja;
		if (archivo == "cerca_horizontal.png") return bmpCercaH;
		if (archivo == "cerca_lateral.png") return bmpCercaL;
		if (archivo == "porton_cerrado.png" || archivo == "porton_abierto.png") return bmpPortonCerrado;
		if (archivo == "escondite.png") return bmpEscondite;
		if (archivo == "banco.png") return bmpBanco;
		if (archivo == "tarima_atril.png") return bmpTarima;
		if (archivo.size() == 0) return bmpPaja;
		return cargarPng(archivo);
	}

	Bitmap^ imagenAnimal(int id)
	{
		Animal* animal = buscarAnimal(id);
		if (animal == NULL) return bmpGallina;
		if (animal->esCerdo()) return bmpCerdo;
		string nombre = animal->getNombre();
		if (nombre == "Oveja") return bmpOveja;
		if (nombre == "Vaca") return bmpVaca;
		if (nombre == "Caballo") return bmpBoxer;
		return bmpGallina;
	}

	void pintarPieza(Graphics^ g, Pieza& p)
	{
		System::Drawing::Rectangle destino(p.x, p.y, p.ancho, p.alto);
		Bitmap^ img = imagenPieza(p.archivo);
		if (p.puerta >= 0 && p.puerta < 5 && abiertas[p.puerta])
		{
			destino.X -= destino.Width / 2;
			destino.Width *= 2;
			img = bmpPortonAbierto;
		}
		g->DrawImage(img, destino);
		if (p.puerta >= 0 && p.puerta < 5 && !abiertas[p.puerta])
		{
			int cx = p.x + p.ancho / 2;
			int cy = p.profundidad - 28;
			Color color = Color::SteelBlue;
			if (p.puerta == 1) color = Color::OliveDrab;
			if (p.puerta == 2) color = Color::IndianRed;
			if (p.puerta == 3) color = Color::Goldenrod;
			if (p.puerta == 4) color = Color::Silver;
			SolidBrush^ brocha = gcnew SolidBrush(color);
			g->FillRectangle(brocha, cx - 9, cy, 18, 16);
			delete brocha;
			g->DrawRectangle(Pens::Black, cx - 9, cy, 18, 16);
		}
	}

	static bool antes(const Capa& a, const Capa& b)
	{
		if (a.profundidad != b.profundidad) return a.profundidad < b.profundidad;
		if (a.tipo != b.tipo) return a.tipo > b.tipo;
		return a.indice < b.indice;
	}

	Bitmap^ copiarFondo(Bitmap^ origen)
	{
		return copiarFondoTam(origen, 2880, 720);
	}

	Bitmap^ copiarFondoTam(Bitmap^ origen, int ancho, int alto)
	{
		if (ancho < 1) ancho = 2880;
		if (alto < 1) alto = 720;
		Bitmap^ bmp = gcnew Bitmap(ancho, alto, Imaging::PixelFormat::Format32bppPArgb);
		Graphics^ g = Graphics::FromImage(bmp);
		g->CompositingMode = CompositingMode::SourceCopy;
		g->InterpolationMode = InterpolationMode::NearestNeighbor;
		g->DrawImage(origen, System::Drawing::Rectangle(0, 0, ancho, alto));
		delete g;
		return bmp;
	}

	Bitmap^ fondoListo()
	{
		if (escenaId == "cabana")
		{
			if (static_cast<Bitmap^>(fondoCabana) == nullptr)
				fondoCabana = pintarLugar(false);
			return fondoCabana;
		}
		if (escenaId == "duelo")
		{
			if (static_cast<Bitmap^>(fondoDuelo) == nullptr)
				fondoDuelo = pintarLugar(true);
			return fondoDuelo;
		}
		if (escenaId == "altillo")
		{
			if (static_cast<Bitmap^>(fondoRapidoAltillo) == nullptr)
				fondoRapidoAltillo = copiarFondo(bmpFondoAltillo);
			return fondoRapidoAltillo;
		}
		if (escenaId == "podio")
		{
			if (static_cast<Bitmap^>(fondoRapidoPodio) == nullptr)
				fondoRapidoPodio = copiarFondo(bmpFondoPodio);
			return fondoRapidoPodio;
		}
		if (escenaId == "jones_piso1")
		{
			if (static_cast<Bitmap^>(fondoRapidoJones1) == nullptr)
				fondoRapidoJones1 = copiarFondoTam(cargarPng("fondo_jones_piso1.png"), 5760, 2880);
			return fondoRapidoJones1;
		}
		if (escenaId == "jones_piso2")
		{
			if (static_cast<Bitmap^>(fondoRapidoJones2) == nullptr)
				fondoRapidoJones2 = copiarFondoTam(cargarPng("fondo_jones_piso2.png"), 5760, 2880);
			return fondoRapidoJones2;
		}
		if (static_cast<Bitmap^>(fondoRapidoCorrales) == nullptr)
			fondoRapidoCorrales = copiarFondo(bmpFondoCorrales);
		return fondoRapidoCorrales;
	}

	Bitmap^ crearDibujo(Pieza& p, bool abierto)
	{
		int w = p.ancho;
		int h = p.alto;
		if (abierto) w *= 2;
		if (w < 1) w = 1;
		if (h < 1) h = 1;
		Bitmap^ bmp = gcnew Bitmap(w, h, Imaging::PixelFormat::Format32bppPArgb);
		Graphics^ g = Graphics::FromImage(bmp);
		g->Clear(Color::Transparent);
		g->InterpolationMode = InterpolationMode::NearestNeighbor;
		g->PixelOffsetMode = PixelOffsetMode::Half;
		g->SmoothingMode = SmoothingMode::None;
		Bitmap^ img = abierto ? bmpPortonAbierto : imagenPieza(p.archivo);
		if (img == nullptr) img = bmpPaja;
		if (!abierto && p.archivo == "jones_armario.png")
		{
			g->TranslateTransform((float)w, 0);
			g->ScaleTransform(-1, 1);
			g->DrawImage(img, System::Drawing::Rectangle(0, 0, w, h));
			g->ResetTransform();
		}
		else g->DrawImage(img, System::Drawing::Rectangle(0, 0, w, h));
		if (!abierto && p.puerta >= 0 && p.puerta < 5)
		{
			int cx = p.ancho / 2;
	
			
			
			
			
			
			
			
			
			
			
			
			
			
			
			
			
			
			
			
			
			
			
			
			
			
			
			
			
			
			
			
			
			
			
			
			
			
			
			
			int cy = p.profundidad - p.y - 28;
			Color color = Color::SteelBlue;
			if (p.puerta == 1) color = Color::OliveDrab;
			if (p.puerta == 2) color = Color::IndianRed;
			if (p.puerta == 3) color = Color::Goldenrod;
			if (p.puerta == 4) color = Color::Silver;
			SolidBrush^ brocha = gcnew SolidBrush(color);
			g->FillRectangle(brocha, cx - 9, cy, 18, 16);
			delete brocha;
			g->DrawRectangle(Pens::Black, cx - 9, cy, 18, 16);
		}
		delete g;
		return bmp;
	}

	int asegurarCapa()
	{
		for (int i = 0; i < (int)capasListas.size(); i++)
			if (capasListas[i].id == escenaId) return i;

		Escena* e = buscarEscena(escenaId);
		CacheEscena capa;
		capa.id = escenaId;
		if (e != NULL)
		{
			for (int i = 0; i < (int)e->piezas.size(); i++)
			{
				CachePieza c;
				Pieza& p = e->piezas[i];
				if (p.profundidad != -2)
				{
					c.normal = crearDibujo(p, false);
					if (p.puerta >= 0 && p.puerta < 5) c.abierto = crearDibujo(p, true);
				}
				capa.piezas.push_back(c);
			}
		}
		capasListas.push_back(capa);
		return (int)capasListas.size() - 1;
	}

	void pintarRapido(Graphics^ g, Pieza& p, int indiceCache, int indicePieza)
	{
		if (indiceCache < 0 || indiceCache >= (int)capasListas.size()) return;
		if (indicePieza < 0 || indicePieza >= (int)capasListas[indiceCache].piezas.size()) return;
		CachePieza& c = capasListas[indiceCache].piezas[indicePieza];
		bool abierto = p.puerta >= 0 && p.puerta < 5 && abiertas[p.puerta];
		Bitmap^ bmp = abierto ? static_cast<Bitmap^>(c.abierto) : static_cast<Bitmap^>(c.normal);
		if (static_cast<Bitmap^>(bmp) == nullptr) return;
		int dx = p.x;
		if (abierto) dx -= p.ancho / 2;
		g->DrawImageUnscaled(bmp, dx, p.y);
	}

	//HAMP Explica: el primer piso tiene muchas cercas. Dibujarlas todas
	// atrasaba el tick y el mismo paso se sentia lento. El altillo tiene pocas.
	bool enVista(int x, int ancho)
	{
		if (anchoVisible < 1.0f) return true;
		float izq = camara - 180.0f;
		float der = camara + anchoVisible + 180.0f;
		if ((float)(x + ancho) < izq) return false;
		if ((float)x > der) return false;
		return true;
	}

	int firmaAbiertas()
	{
		int m = 0;
		for (int i = 0; i < 5; i++) if (abiertas[i]) m |= (1 << i);
		return m;
	}

	void pintarEstatico(Graphics^ g)
	{
		Escena* e = buscarEscena(escenaId);
		if (e == NULL) return;
		g->CompositingMode = CompositingMode::SourceCopy;
		g->DrawImageUnscaled(fondoListo(), 0, 0);
		g->CompositingMode = CompositingMode::SourceOver;

		int cache = asegurarCapa();
		vector<Capa> capas;
		for (int i = 0; i < (int)e->piezas.size(); i++)
		{
			if (e->piezas[i].profundidad == -2) continue;
			Capa c;
			c.profundidad = e->piezas[i].profundidad;
			c.tipo = 0;
			c.indice = i;
			capas.push_back(c);
		}
		for (int i = 1; i < (int)capas.size(); i++)
		{
			Capa clave = capas[i];
			int j = i - 1;
			while (j >= 0 && antes(clave, capas[j]))
			{
				capas[j + 1] = capas[j];
				j--;
			}
			capas[j + 1] = clave;
		}
		for (int i = 0; i < (int)capas.size(); i++)
			pintarRapido(g, e->piezas[capas[i].indice], cache, capas[i].indice);
	}

	Bitmap^ obtenerFondoCocido()
	{
		if (static_cast<Bitmap^>(mapaDirecto) != nullptr && esMapaNuevo())
			return mapaDirecto;
		int firma = firmaAbiertas();
		if (fondoCocidoId == escenaId && firmaFondo == firma && static_cast<Bitmap^>(fondoCocido) != nullptr)
			return fondoCocido;
		int wFondo = anchoMundo > 0 ? anchoMundo : 2880;
		int hFondo = altoMundo > 0 ? altoMundo : 720;
		Bitmap^ bmp = gcnew Bitmap(wFondo, hFondo, PixelFormat::Format32bppPArgb);
		Graphics^ g = Graphics::FromImage(bmp);
		g->InterpolationMode = InterpolationMode::NearestNeighbor;
		g->PixelOffsetMode = PixelOffsetMode::Half;
		g->SmoothingMode = SmoothingMode::None;
		pintarEstatico(g);
		delete g;
		fondoCocido = bmp;
		fondoCocidoId = escenaId;
		firmaFondo = firma;
		return fondoCocido;
	}

	void anclarMundo()
	{
		camaraAntes = camara;
		if (cerdo != NULL) cerdo->anclar();
		if (cazador != NULL) cazador->anclar();
		if (jonesNpc != NULL) jonesNpc->anclar();
		if (napoleonNpc != NULL) napoleonNpc->anclar();
		if (secuaz1 != NULL) secuaz1->anclar();
		if (secuaz2 != NULL) secuaz2->anclar();
		if (cuervo != NULL) cuervo->anclar();
		if (boxer != NULL) boxer->anclar();
		if (granjero != NULL) granjero->anclar();
		for (int i = 0; i < (int)animales.size(); i++) animales[i]->anclar();
		for (int i = 0; i < (int)ratas.size(); i++) ratas[i]->anclar();
		for (int i = 0; i < (int)humanos.size(); i++) humanos[i]->anclar();
		for (int i = 0; i < (int)proyectiles.size(); i++) proyectiles[i]->anclar();
	}

	void aplicarVisualTodos()
	{
		if (cerdo != NULL) cerdo->aplicarVisual(alfaDibujo);
		if (cazador != NULL) cazador->aplicarVisual(alfaDibujo);
		if (jonesNpc != NULL) jonesNpc->aplicarVisual(alfaDibujo);
		if (napoleonNpc != NULL) napoleonNpc->aplicarVisual(alfaDibujo);
		if (secuaz1 != NULL) secuaz1->aplicarVisual(alfaDibujo);
		if (secuaz2 != NULL) secuaz2->aplicarVisual(alfaDibujo);
		if (cuervo != NULL) cuervo->aplicarVisual(alfaDibujo);
		if (boxer != NULL) boxer->aplicarVisual(alfaDibujo);
		if (granjero != NULL) granjero->aplicarVisual(alfaDibujo);
		for (int i = 0; i < (int)animales.size(); i++) animales[i]->aplicarVisual(alfaDibujo);
		for (int i = 0; i < (int)ratas.size(); i++) ratas[i]->aplicarVisual(alfaDibujo);
		for (int i = 0; i < (int)humanos.size(); i++) humanos[i]->aplicarVisual(alfaDibujo);
		for (int i = 0; i < (int)proyectiles.size(); i++) proyectiles[i]->aplicarVisual(alfaDibujo);
	}

	System::Drawing::Rectangle rectPieza(Pieza& p)
	{
		int x = p.x;
		int w = p.ancho;
		if (p.puerta >= 0 && p.puerta < 5 && abiertas[p.puerta])
		{
			x -= p.ancho / 2;
			w = p.ancho * 2;
		}
		return System::Drawing::Rectangle(x, p.y, w, p.alto);
	}

	void cubrir(Graphics^ g, System::Drawing::Rectangle cuerpo, int pie)
	{
		Escena* e = buscarEscena(escenaId);
		if (e == NULL) return;
		int cache = asegurarCapa();
		for (int i = 0; i < (int)e->piezas.size(); i++)
		{
			Pieza& p = e->piezas[i];
			if (p.profundidad < pie) continue;
			//HAMP Explica: si el chancho esta sobre la tarima, el dibujo
			// no debe taparlo. Asi se ve parado encima.
			if (p.nombre == "atril") continue;
			if (!rectPieza(p).IntersectsWith(cuerpo)) continue;
			pintarRapido(g, p, cache, i);
		}
	}

	Bitmap^ atlasDe(Animal* animal)
	{
		if (animal == NULL) return nullptr;
		string nombre = animal->getNombre();
		if (nombre == "Oveja") return atlasOveja;
		if (nombre == "Cerdito") return atlasCerdo;
		if (nombre == "Bola de Nieve") return atlasBola;
		if (nombre == "Napoleon") return atlasNapoleon;
		if (nombre == "Vaca") return atlasVaca;
		if (nombre == "Caballo") return atlasBoxer;
		return atlasGallina;
	}

	Bitmap^ atlasDeRata(int id)
	{
		if (id < 0 || id > 4) return nullptr;
		return atlasRata[id];
	}

	// Si hay hoja 8x8 se usa esa. Si no, queda el PNG de 4x4.
	void dibujarVivo(Graphics^ g, Sprite* quien, Bitmap^ hojaVieja, Bitmap^ atlas, bool horizontal)
	{
		if (quien == NULL) return;
		if (atlas != nullptr) quien->dibujarAtlas(g, atlas, horizontal);
		else if (hojaVieja != nullptr) quien->dibujar(g, hojaVieja);
	}

	void avanzarDibujos(int milis)
	{
		if (cerdo != NULL)
			cerdo->avanzarAtlas(milis, cerdo->getDx() != 0 || cerdo->getDy() != 0, 16);
		if (cazador != NULL)
			cazador->avanzarAtlas(milis, cazador->getDx() != 0 || cazador->getDy() != 0, 16);
		if (jonesNpc != NULL)
			jonesNpc->avanzarAtlas(milis, jonesNpc->getDx() != 0 || jonesNpc->getDy() != 0, 16);
		if (napoleonNpc != NULL)
			napoleonNpc->avanzarAtlas(milis, napoleonNpc->getDx() != 0 || napoleonNpc->getDy() != 0, 16);
		if (secuaz1 != NULL)
			secuaz1->avanzarAtlas(milis, secuaz1->getDx() != 0 || secuaz1->getDy() != 0, 16);
		if (secuaz2 != NULL)
			secuaz2->avanzarAtlas(milis, secuaz2->getDx() != 0 || secuaz2->getDy() != 0, 16);
		for (int i = 0; i < (int)animales.size(); i++)
			animales[i]->avanzarAtlas(milis, animales[i]->getDx() != 0 || animales[i]->getDy() != 0, 16);
		for (int i = 0; i < (int)ratas.size(); i++)
			ratas[i]->avanzarAtlas(milis, ratas[i]->getDx() != 0 || ratas[i]->getDy() != 0, 32);
		if (cuervo != NULL)
			cuervo->avanzarAtlas(milis, cuervo->getDx() != 0 || cuervo->getDy() != 0, 16);
		accionBoxer.avanzar(milis);
		if (accionBoxer.tomarProyectil()) soltarProyectilJugador();
		if (accionBoxer.tomarEntrega() && !llaveroEntregado)
		{
			llaveroEntregado = true;
			aviso = "El custodio suelta el llavero. Pasa al inventario una sola vez.";
			fxPendiente = "fx_llave.wav";
		}
		efectoTiro.avanzar(milis);
		avanzarNivel23(milis);
	}

	void dibujarVivos(Graphics^ g)
	{
		if (enJones)
		{
			dibujarCombate(g);
			return;
		}
		Escena* e = buscarEscena(escenaId);
		if (e == NULL) return;

		vector<Capa> capas;
		Capa jugador;
		jugador.profundidad = (int)cerdo->getPieVisualY();
		jugador.tipo = 1;
		jugador.indice = 0;
		capas.push_back(jugador);

		if (escenaId == "corrales")
		{
			Capa guia;
			guia.profundidad = (int)cuervo->getPieVisualY();
			guia.tipo = 4;
			guia.indice = 0;
			capas.push_back(guia);
		}

		for (int i = 0; i < (int)animales.size(); i++)
		{
			if (animales[i]->getEscena() != escenaId) continue;
			Capa c;
			c.profundidad = (int)animales[i]->getPieVisualY();
			c.tipo = 2;
			c.indice = i;
			capas.push_back(c);
		}

		for (int i = 0; i < (int)ratas.size(); i++)
		{
			if (escenaId != "altillo" || !ratas[i]->estaVisible()) continue;
			Capa c;
			c.profundidad = (int)ratas[i]->getPieVisualY();
			c.tipo = 3;
			c.indice = i;
			capas.push_back(c);
		}

		for (int i = 1; i < (int)capas.size(); i++)
		{
			Capa clave = capas[i];
			int j = i - 1;
			while (j >= 0 && antes(clave, capas[j]))
			{
				capas[j + 1] = capas[j];
				j--;
			}
			capas[j + 1] = clave;
		}

		for (int i = 0; i < (int)capas.size(); i++)
		{
			Sprite* quien = NULL;
			if (capas[i].tipo == 1)
			{
				Bitmap^ hojaJ = bmpViejo;
				Bitmap^ atlasJ = atlasViejo;
				if (fase == 1 || fase == 2) { hojaJ = bmpBoxer; atlasJ = atlasBoxer; }
				if (protagonistaBola) { hojaJ = bmpCerdo; atlasJ = atlasBola; if (static_cast<Bitmap^>(atlasBola) == nullptr) atlasJ = atlasCerdo; }
				if (fase >= 3)
				{
					hojaJ = bmpCerdo;
					atlasJ = atlasBola;
					if (static_cast<Bitmap^>(atlasBola) == nullptr) atlasJ = atlasCerdo;
				}
				if (getDerrota())
				{
					bool bola = protagonistaBola || fase >= 3;
					RebelionGranja::dibujarCaida(g, cargarPng(bola ? "caida_bola.png" : "caida_boxer.png"),
						(float)cerdo->getPieX(), (float)cerdo->getPieY(),
						cerdo->getAncho() * (bola ? 1.14f : 1.25f), bola && cerdo->getDirAtlas() == 3);
				}
				else if (accionBoxer.enCurso())
					accionBoxer.dibujar(g, cerdo->getPieX(), cerdo->getPieY(), cerdo->getAncho(), cerdo->getAlto());
				else
					dibujarVivo(g, cerdo, hojaJ, atlasJ, false);
				quien = cerdo;
			}
			else if (capas[i].tipo == 2)
			{
				Animal* animal = animales[capas[i].indice];
				int gr = grupoDe(animal);
				bool pose = fase == 1 && gr >= 0 && (grupoOk[gr] || poseTicks[gr] > 0);
				if (pose && dibujarPose(g, animal, gr)) quien = animal;
				else
				{
					dibujarVivo(g, animal, imagenAnimal(animal->getId()), atlasDe(animal), false);
					quien = animal;
				}
			}
			else if (capas[i].tipo == 3)
			{
				dibujarVivo(g, ratas[capas[i].indice], bmpRatas, atlasDeRata(ratas[capas[i].indice]->getIdRata()), true);
				quien = ratas[capas[i].indice];
			}
			else
			{
				dibujarVivo(g, cuervo, bmpCuervo, atlasCuervo, false);
				quien = cuervo;
			}
			if (quien != NULL) cubrir(g, quien->getCuerpoVisual(), (int)quien->getPieVisualY());
		}

		if (fase >= 2 && !esMapaNuevo()) dibujarCapitulo(g);
		if (esMapaNuevo()) dibujarNivel23(g);

		if (debug)
		{
			Pen^ rojo = gcnew Pen(Color::FromArgb(220, 235, 70, 70), 2);
			for (int i = 0; i < (int)e->piezas.size(); i++)
			{
				Pieza& p = e->piezas[i];
				if (p.colAncho <= 0 || p.colAlto <= 0) continue;
				if (p.puerta >= 0 && abiertas[p.puerta]) continue;
				g->DrawRectangle(rojo, p.colX, p.colY, p.colAncho, p.colAlto);
			}
			delete rojo;
			g->DrawRectangle(Pens::Lime, cerdo->getPies());
		}
	}

	void dibujarMundo(Graphics^ g)
	{
		Escena* e = buscarEscena(escenaId);
		if (e == NULL) return;

		g->CompositingMode = CompositingMode::SourceCopy;
		g->DrawImageUnscaled(fondoListo(), 0, 0);
		g->CompositingMode = CompositingMode::SourceOver;

		int cache = asegurarCapa();
		for (int i = 0; i < (int)e->piezas.size(); i++)
			if (e->piezas[i].profundidad == -1 && enVista(e->piezas[i].x, e->piezas[i].ancho))
				pintarRapido(g, e->piezas[i], cache, i);

		vector<Capa> capas;
		for (int i = 0; i < (int)e->piezas.size(); i++)
		{
			if (e->piezas[i].profundidad < 0) continue;
			if (!enVista(e->piezas[i].x, e->piezas[i].ancho)) continue;
			Capa c;
			c.profundidad = e->piezas[i].profundidad;
			c.tipo = 0;
			c.indice = i;
			capas.push_back(c);
		}

		Capa jugador;
		jugador.profundidad = cerdo->getPieY();
		jugador.tipo = 1;
		jugador.indice = 0;
		capas.push_back(jugador);

		if (escenaId == "corrales")
		{
			Capa guia;
			guia.profundidad = cuervo->getPieY();
			guia.tipo = 4;
			guia.indice = 0;
			capas.push_back(guia);
		}

		for (int i = 0; i < (int)animales.size(); i++)
		{
			if (animales[i]->getEscena() != escenaId) continue;
			Capa c;
			c.profundidad = animales[i]->getPieY();
			c.tipo = 2;
			c.indice = i;
			capas.push_back(c);
		}

		for (int i = 0; i < (int)ratas.size(); i++)
		{
			if (escenaId != "altillo" || !ratas[i]->estaVisible()) continue;
			Capa c;
			c.profundidad = ratas[i]->getPieY();
			c.tipo = 3;
			c.indice = i;
			capas.push_back(c);
		}

		for (int i = 1; i < (int)capas.size(); i++)
		{
			Capa clave = capas[i];
			int j = i - 1;
			while (j >= 0 && antes(clave, capas[j]))
			{
				capas[j + 1] = capas[j];
				j--;
			}
			capas[j + 1] = clave;
		}

		for (int i = 0; i < (int)capas.size(); i++)
		{
			if (capas[i].tipo == 0) pintarRapido(g, e->piezas[capas[i].indice], cache, capas[i].indice);
			else if (capas[i].tipo == 1) dibujarVivo(g, cerdo, bmpViejo, atlasViejo, false);
			else if (capas[i].tipo == 2) dibujarVivo(g, animales[capas[i].indice], imagenAnimal(animales[capas[i].indice]->getId()), atlasDe(animales[capas[i].indice]), false);
			else if (capas[i].tipo == 3) dibujarVivo(g, ratas[capas[i].indice], bmpRatas, atlasDeRata(ratas[capas[i].indice]->getIdRata()), true);
			else dibujarVivo(g, cuervo, bmpCuervo, atlasCuervo, false);
		}

		if (debug || editor)
		{
			Pen^ rojo = gcnew Pen(Color::FromArgb(220, 235, 70, 70), 2);
			for (int i = 0; i < (int)e->piezas.size(); i++)
			{
				Pieza& p = e->piezas[i];
				if (p.colAncho <= 0 || p.colAlto <= 0) continue;
				if (p.puerta >= 0 && abiertas[p.puerta]) continue;
				g->DrawRectangle(rojo, p.colX, p.colY, p.colAncho, p.colAlto);
			}
			delete rojo;
			System::Drawing::Rectangle pies = cerdo->getPies();
			g->DrawRectangle(Pens::Lime, pies);
			for (int i = 0; i < (int)conexiones.size(); i++)
			{
				if (conexiones[i].desde != escenaId) continue;
				g->DrawRectangle(Pens::Cyan, conexiones[i].x, conexiones[i].y, conexiones[i].ancho, conexiones[i].alto);
			}
			for (int i = 0; i < (int)ratas.size(); i++)
			{
				if (escenaId != "altillo") continue;
				g->DrawLine(Pens::Yellow, ratas[i]->getAX(), ratas[i]->getAY(), ratas[i]->getBX(), ratas[i]->getBY());
			}
			for (int i = 0; i < (int)animales.size(); i++)
			{
				if (animales[i]->getEscena() != escenaId) continue;
				animales[i]->dibujarRectangulo(g);
			}
		}
	}

	static void copiarArchivo(const string& desde, const string& hacia)
	{
		ifstream in(desde.c_str(), ios::binary);
		if (!in) return;
		ofstream out(hacia.c_str(), ios::binary);
		out << in.rdbuf();
	}

public:
	int puntosHistoria()
	{
		if (n3completo) return 600;
		int puntos = fase >= 2 ? 100 : 0;
		if (fase < 2)
		{
			for (bool abierta : abiertas) if (abierta) puntos += 8;
			for (bool convencido : grupoOk) if (convencido) puntos += 15;
			return puntos;
		}
		if (n2completo) puntos += 200;
		else if (enJones)
		{
			int total = (int)humanos.size() + (granjero != nullptr ? 1 : 0);
			int vencidos = total - enemigosVivos();
			puntos += pisoJones == 1 ? 50 + vencidos * 12 : 110 + vencidos * 25;
		}
		else puntos += (vioHuellas ? 20 : 0) + (vioSacos ? 20 : 0);
		if (protagonistaBola)
		{
			int tramo = tramoSigiloIntegrado();
			puntos += tramo == 2 ? 225 : tramo == 1 ? 150 : tramo == 0 ? 75 : 0;
		}
		return puntos;
	}

	int capituloDelPuntaje() { return protagonistaBola || n3completo ? 3 : fase >= 2 ? 2 : 1; }
	bool terminoCampania() { return n3completo; }
	bool terminoNivelDos() { return n2completo; }

	Juego(const string& carpetaDatos, bool continuar, int capitulo)
	{
		carpeta = carpetaDatos;
		carpetaAssets = carpetaDatos;
		{
			int corteAssets = (int)carpetaAssets.find_last_of("\\/");
			if (corteAssets > 0) carpetaAssets = carpetaAssets.substr(0, corteAssets);
			carpetaAssets = unir(carpetaAssets, "assets");
		}
		error = "";
		listo = false;
		cerdo = NULL;
		cuervo = NULL;
		reiniciarCapitulo();
		escenaId = "corrales";
		terminado = false;
		pedirEspera = false;
		pedirCuervo = false;
		tipoCuervo = 0;
		debug = false;
		editor = false;
		arrastrando = false;
		grupoCompleto = false;
		forzarCamara = true;
		vistaLista = false;
		cambioHecho = false;
		fundidoTicks = 0;
		estadoPaso = Libre;
		indicePaso = 0;
		transicionUsada = -1;
		aviso = "Busca las cinco llaves en el altillo. La escalera esta a la derecha.";
		camara = 0;
		camaraAntes = 0;
		alfaDibujo = 1;
		acumuladoMs = 0;
		cortarCamara = false;
		firmaFondo = -1;
		fondoCocidoId = "";
		srand((unsigned)time(NULL));
		escala = 1;
		offsetX = 0;
		anchoVisible = 1000;
		centroEditor = 1440;
		elegida = NULL;
		ultimoRatonX = 0;
		ultimoRatonY = 0;
		//HAMP Explica: al inicio no hay ninguna llave ni porton abierto.
		// La llave solo se prende al recoger su rata en el altillo.
		for (int i = 0; i < 5; i++)
		{
			llaves[i] = false;
			abiertas[i] = false;
		}
		if (!cargar()) return;
		crearEscenasExtra();

		Escena* inicio = buscarEscena("corrales");
		cerdo = new Cerdo(inicio->spawnX, inicio->spawnY);
		//HAMP Explica: entre el corral 2 y el 3, en el pasillo, no dentro de un corral.
		cuervo = new Cuervo(1810, 430);
		centroEditor = (float)cerdo->getPieX();
		listo = true;
		if (continuar) cargarProgreso();
		else if (capitulo == 2 || capitulo == 3) prepararSelector(capitulo);
	}

	~Juego()
	{
		if (cerdo != NULL) delete cerdo;
		if (cuervo != NULL) delete cuervo;
		if (cazador != NULL) delete cazador;
		if (jonesNpc != NULL) delete jonesNpc;
		if (napoleonNpc != NULL) delete napoleonNpc;
		if (secuaz1 != NULL) delete secuaz1;
		if (secuaz2 != NULL) delete secuaz2;
		if (boxer != NULL) delete boxer;
		borrarEnemigos();
		borrarProyectiles();
		for (int i = 0; i < (int)animales.size(); i++) delete animales[i];
		for (int i = 0; i < (int)ratas.size(); i++) delete ratas[i];
	}

	void tomarImagenes(Bitmap^ fondoCorrales, Bitmap^ fondoAltillo, Bitmap^ fondoPodio,
		Bitmap^ paja, Bitmap^ cercaH, Bitmap^ cercaL, Bitmap^ portonCerrado, Bitmap^ portonAbierto,
		Bitmap^ escondite, Bitmap^ banco, Bitmap^ tarima, Bitmap^ imgCerdo, Bitmap^ boxer,
		Bitmap^ oveja, Bitmap^ vaca, Bitmap^ gallina, Bitmap^ viejo, Bitmap^ imgCuervo, Bitmap^ imgRatas)
	{
		bmpFondoCorrales = fondoCorrales;
		bmpFondoAltillo = fondoAltillo;
		bmpFondoPodio = fondoPodio;
		bmpPaja = paja;
		bmpCercaH = cercaH;
		bmpCercaL = cercaL;
		bmpPortonCerrado = portonCerrado;
		bmpPortonAbierto = portonAbierto;
		bmpEscondite = escondite;
		bmpBanco = banco;
		bmpTarima = tarima;
		bmpCerdo = imgCerdo;
		bmpBoxer = boxer;
		bmpOveja = oveja;
		bmpVaca = vaca;
		bmpGallina = gallina;
		bmpViejo = viejo;
		bmpCuervo = imgCuervo;
		bmpRatas = imgRatas;
	}

	void tomarAtlas(Bitmap^ viejo, Bitmap^ cerdoCorral, Bitmap^ boxer, Bitmap^ oveja, Bitmap^ vaca,
		Bitmap^ gallina, Bitmap^ cuervo, Bitmap^ rata0, Bitmap^ rata1, Bitmap^ rata2, Bitmap^ rata3, Bitmap^ rata4)
	{
		atlasViejo = viejo;
		atlasCerdo = cerdoCorral;
		atlasBoxer = boxer;
		atlasOveja = oveja;
		atlasVaca = vaca;
		atlasGallina = gallina;
		atlasCuervo = cuervo;
		atlasRata[0] = rata0;
		atlasRata[1] = rata1;
		atlasRata[2] = rata2;
		atlasRata[3] = rata3;
		atlasRata[4] = rata4;
	}

	bool getListo() { return listo; }
	string getError() { return error; }
	bool getTerminado() { return terminado; }
	bool getDebug() { return debug; }
	bool getEditor() { return editor; }
	float getFundido()
	{
		if (fundidoTicks <= 0) return 0;
		float t = 1.0f - fabsf((float)fundidoTicks - 5.0f) / 5.0f;
		if (t < 0) t = 0;
		return t;
	}
	float getEscala() { return escala; }
	float getCamara() { return camara; }
	float getOffsetX() { return offsetX; }

	void alternarDebug() { debug = !debug; }

	void alternarEditor()
	{
		editor = !editor;
		arrastrando = false;
		elegida = NULL;
		fondoCocidoId = "";
		if (cerdo != NULL) centroEditor = (float)cerdo->getPieX();
		aviso = editor ? "Editor de piezas. Arrastra, flechas mueven la camara, Ctrl+S guarda." : "Vuelves al juego.";
	}

	void soltarArrastre() { arrastrando = false; }

	string getNombreEscena()
	{
		Escena* e = buscarEscena(escenaId);
		if (e == NULL) return escenaId;
		return e->nombre;
	}

	string getAviso() { return aviso; }

	int getTotalLlaves()
	{
		int n = 0;
		for (int i = 0; i < 5; i++) if (llaves[i]) n++;
		return n;
	}

	int getTotalPuertas()
	{
		int n = 0;
		for (int i = 0; i < 5; i++) if (abiertas[i]) n++;
		return n;
	}

	// Un corral cuenta si su porton esta abierto o sus animales ya salieron.
	int getCorralesLiberados()
	{
		int n = 0;
		for (int c = 0; c < 5; c++)
		{
			bool hay = false;
			bool libres = true;
			for (int i = 0; i < (int)animales.size(); i++)
			{
				if (animales[i]->getCorral() != c) continue;
				hay = true;
				if (!animalYaLibre(animales[i])) libres = false;
			}
			if (hay && libres) n++;
		}
		return n;
	}

	int getTotalAnimales() { return (int)animales.size(); }

	int getTotalLlegaron()
	{
		int n = 0;
		for (int i = 0; i < (int)animales.size(); i++) if (animales[i]->getLlego()) n++;
		return n;
	}

	string getTextoLlaves()
	{
		string nombres[5] = { "Azul", "Verde", "Roja", "Dorada", "Plateada" };
		string texto = "";
		for (int i = 0; i < 5; i++)
		{
			if (i > 0) texto += "\n";
			texto += nombres[i] + ": ";
			texto += llaves[i] ? "SI" : "no";
		}
		return texto;
	}

	bool consumirEspera()
	{
		if (!pedirEspera) return false;
		pedirEspera = false;
		return true;
	}

	bool consumirCuervo()
	{
		if (!pedirCuervo) return false;
		pedirCuervo = false;
		return true;
	}

	int getTipoCuervo() { return tipoCuervo; }

	bool getTodosLiberados()
	{
		if (animales.size() == 0) return false;
		for (int i = 0; i < (int)animales.size(); i++)
			if (!animalYaLibre(animales[i])) return false;
		return true;
	}

	string getNombresSinLiberar()
	{
		string lista = "";
		int faltan = 0;
		for (int i = 0; i < (int)animales.size(); i++)
			if (!animalYaLibre(animales[i])) faltan++;
		int puestos = 0;
		for (int i = 0; i < (int)animales.size(); i++)
		{
			if (animalYaLibre(animales[i])) continue;
			if (puestos > 0)
			{
				if (puestos == faltan - 1) lista += " y ";
				else lista += ", ";
			}
			lista += nombreVisible(i);
			puestos++;
		}
		if (lista.size() == 0) lista = "nadie";
		return lista;
	}

	string getNombresSinLlave()
	{
		string nombres[5] = { "azul", "verde", "roja", "dorada", "plateada" };
		string lista = "";
		int faltan = 0;
		for (int i = 0; i < 5; i++) if (!llaves[i]) faltan++;
		int puestos = 0;
		for (int i = 0; i < 5; i++)
		{
			if (llaves[i]) continue;
			if (puestos > 0)
			{
				if (puestos == faltan - 1) lista += " y ";
				else lista += ", ";
			}
			lista += nombres[i];
			puestos++;
		}
		if (lista.size() == 0) lista = "ninguna";
		return lista;
	}

	string getNombresFaltan()
	{
		string lista = "";
		int faltan = 0;
		for (int i = 0; i < (int)animales.size(); i++)
			if (!animales[i]->getLlego()) faltan++;
		int puestos = 0;
		for (int i = 0; i < (int)animales.size(); i++)
		{
			if (animales[i]->getLlego()) continue;
			if (puestos > 0)
			{
				if (puestos == faltan - 1) lista += " y ";
				else lista += ", ";
			}
			lista += nombreVisible(i);
			puestos++;
		}
		if (lista.size() == 0) lista = "los que faltan";
		return lista;
	}

	string getTextoFaltan()
	{
		if (getTotalLlegaron() == (int)animales.size()) return "Todos llegaron al podio.";
		string texto = "Falta: ";
		bool alguno = false;
		for (int i = 0; i < (int)animales.size(); i++)
		{
			if (animales[i]->getLlego()) continue;
			if (alguno) texto += ", ";
			texto += nombreVisible(i);
			alguno = true;
		}
		return texto;
	}

	string getContexto()
	{
		if (enJones) return aviso;
		if (!listo) return error;
		if (esMapaNuevo()) return getContextoNuevo();
		if (editor) return "F2 jugar | Arrastrar pieza | Shift grupo | Ctrl+S guardar";
		if (fase == 4) return "E: volver al menú. Esc: pausa.";
		if (fase == 1) return textoBoxer();
		if (fase == 2) return textoCabana();
		if (fase == 3) return textoDuelo();
		if (estadoPaso != Libre) return "Espera a terminar de cruzar.";
		if (rataCerca() != NULL) return "E: recuperar la llave de esta rata";
		if (cuervoCerca())
		{
			if (vozCuervoHecha) return "Abre cada porton con su llave. Jones sigue en la cabana.";
			return "E: escuchar al cuervo";
		}
		int puerta = puertaCerca();
		if (puerta >= 0)
		{
			if (abiertas[puerta]) return "E: cerrar el corral";
			if (llaves[puerta]) return "E: abrir el corral";
			return "Falta esta llave. Busca su rata en el altillo.";
		}
		Conexion* c = conexionCerca();
		if (c != NULL)
		{
			if (c->id == "ir_podio" && !getTodosLiberados())
				return "E: el Viejo Mayor dice a quien falta liberar";
			return "E: " + c->etiqueta;
		}
		if (atrilCerca())
		{
			if (terminado) return "El nivel ya esta completo.";
			if (getTotalLlegaron() == (int)animales.size()) return "E: el Viejo Mayor habla. Termina el nivel.";
			return "E: ver quienes faltan por llegar.";
		}
		if (escenaId == "corrales") return "Escalera a la derecha. Puerta del podio al fondo.";
		if (escenaId == "altillo") return "Acercate a una rata visible y pulsa E.";
		return "WASD o flechas. E interactua. F1 choques. F2 editor.";
	}

	void interactuar()
	{
		if (enJones)
		{
			if (victoria) continuarTrasJones();
			else recogerPildoraJones();
			return;
		}
		if (!listo || editor || estadoPaso != Libre) return;
		if (fase == 1) { hablarBoxer(); return; }
		if (esMapaNuevo()) { interactuarNivel23(); return; }
		if (fase >= 2 && fase < 4) { actuarCapitulo(); return; }

		Rata* rata = rataCerca();
		if (rata != NULL)
		{
			llaves[rata->getLlave()] = true;
			rata->recoger();
			aviso = "Tomamos las cinco llaves del gancho. Las escondimos para que Jones no vuelva a encerrarnos.";
			if (!vozRataHecha)
			{
				vozRataHecha = true;
				vozPendiente = "nivel1_voces/N1_04_RATA.wav";
			}
			fxPendiente = "fx_llave.wav";
			guardarProgreso();
			return;
		}

		if (cuervoCerca())
		{
			abrirConCuervo();
			return;
		}

		int puerta = puertaCerca();
		if (puerta >= 0)
		{
			if (!abiertas[puerta] && !llaves[puerta])
			{
				aviso = "Busca la rata de esa llave en el altillo.";
				return;
			}
			if (abiertas[puerta] && alguienEnUmbral(puerta))
			{
				aviso = "Espera a que crucen el porton.";
				return;
			}
			abiertas[puerta] = !abiertas[puerta];
			if (abiertas[puerta])
			{
				fxPendiente = "fx_porton.wav";
				if (!vozCorral[puerta])
				{
					vozCorral[puerta] = true;
					if (puerta == 0) { aviso = "Marco a dos de nosotras. Esa carreta viene por la manana."; vozPendiente = "nivel1_voces/N1_06_GALLINA.wav"; }
					else if (puerta == 1) { aviso = "Si Jones nos descubre, volvera a poner el candado."; vozPendiente = "nivel1_voces/N1_07_OVEJA.wav"; }
					else if (puerta == 2) { aviso = "Van a llevarme lejos de todos?"; vozPendiente = "nivel1_voces/N1_08_CERDITO.wav"; }
					else if (puerta == 3) { aviso = "Se llevo la leche y mis crias aun tienen hambre."; vozPendiente = "nivel1_voces/N1_09_VACA.wav"; }
					else { aviso = "Cargue esos sacos hasta la cabana. Ahora no nos deja tocarlos."; vozPendiente = "nivel1_voces/N1_10_BOXER.wav"; }
				}
				else aviso = "Corral abierto. Salen hacia el podio.";
				guardarProgreso();
			}
			else aviso = "Corral cerrado.";
			return;
		}

		Conexion* c = conexionCerca();
		if (c != NULL)
		{
			//HAMP Explica: la puerta mira los portones abiertos, no si ya
			// caminaron hasta el podio. Si no, el aviso no se iba nunca.
			if (c->id == "ir_podio" && !getTodosLiberados())
			{
				pedirEspera = true;
				aviso = "Todavia faltan corrales por liberar. El Viejo Mayor no cruza.";
				return;
			}
			iniciarSecuencia(buscarTransicion(c->id));
			return;
		}

		if (atrilCerca())
		{
			if (getTotalLlegaron() == (int)animales.size())
			{
				terminado = true;
				aviso = "Todos llegaron. El Viejo Mayor puede hablar.";
			}
			else aviso = getTextoFaltan();
			return;
		}

		aviso = "Acercate a una rata, un porton, el cuervo, la escalera, la puerta o el atril.";
	}

	void pasoLogico(Direccion tecla, int anchoPanel, int altoPanel)
	{
		if (getDerrota()) return;
		if (enJones)
		{
			pasoCombate(tecla);
			calcularVista(anchoPanel, altoPanel);
			return;
		}
		if (fase >= 1)
		{
			if (esperandoTexto || finNivel || accionBoxer.enCurso() || esperaCine || !cortePedido.empty() || (enCorredorFinal() && tramoEmbestida != 0)) tecla = Ninguno;
			moverJugador(tecla);
			if (cerdo != NULL && !finNivel && !accionBoxer.enCurso() && (cerdo->getDx() != 0 || cerdo->getDy() != 0))
			{
				pasoFx++;
				if (pasoFx >= 16) { pasoFx = 0; if (fxPendiente.empty()) fxPendiente = "fx_paso.wav"; }
			}
			if (fase == 1) moverPodio();
			if (escenaId == "n2_camino_alba" || esMapaNuevo()) pasoNivel23();
			calcularVista(anchoPanel, altoPanel);
			return;
		}
		if (estadoPaso != Libre) avanzarSecuencia();
		else moverJugador(tecla);

		actualizarAnimales();
		for (int i = 0; i < (int)ratas.size(); i++)
		{
			int x0 = ratas[i]->getX();
			int y0 = ratas[i]->getY();
			ratas[i]->mover(Ninguno, 2880, 720);
			if (chocaCaja(ratas[i]->getPies()))
			{
				ratas[i]->setX(x0);
				ratas[i]->setY(y0);
				ratas[i]->desviar();
			}
		}
		cuervo->mover(Ninguno, 2880, 720);
		calcularVista(anchoPanel, altoPanel);
	}

	//HAMP Explica: el paso logico es de 30 ms, la velocidad normal.
	// El mapa se dibuja varias veces en ese lapso para no ir a saltos.
	void mover(Direccion tecla, int anchoPanel, int altoPanel, int milis)
	{
		if (milis < 0) milis = 0;
		if (milis > 45) milis = 45;
		if (!listo || getDerrota()) return;
		if (editor)
		{
			alfaDibujo = 1;
			if (tecla == Izquierda) centroEditor -= 18;
			if (tecla == Derecha) centroEditor += 18;
			if (centroEditor < 0) centroEditor = 0;
			if (centroEditor > 2880) centroEditor = 2880;
			calcularVista(anchoPanel, altoPanel);
			camaraAntes = camara;
			return;
		}

		acumuladoMs += milis;
		int vueltas = 0;
		while (acumuladoMs >= 30 && vueltas < 2)
		{
			anclarMundo();
			Sprite::milisegundos = 30;
			pasoLogico(tecla, anchoPanel, altoPanel);
			acumuladoMs -= 30;
			vueltas++;
		}
		alfaDibujo = acumuladoMs / 30.0f;
		if (alfaDibujo < 0) alfaDibujo = 0;
		if (alfaDibujo > 1) alfaDibujo = 1;
		aplicarVisualTodos();
		if (!getDerrota()) avanzarDibujos(milis);
	}

	void dibujar(Graphics^ g, int anchoPanel, int altoPanel)
	{
		if (!listo) return;
		if (!vistaLista || cortarCamara) calcularVista(anchoPanel, altoPanel);
		else
		{
			float altoMapa = altoMundo > 0 ? (float)altoMundo : 720.0f;
			escala = altoPanel / altoMapa;
			if (escala < 0.1f) escala = 0.1f;
			anchoVisible = anchoPanel / escala;
			offsetX = 0;
			if ((float)anchoMundo * escala < anchoPanel) offsetX = (anchoPanel - (float)anchoMundo * escala) / 2.0f;
		}

		if (editor)
		{
			if (static_cast<Bitmap^>(lienzo) == nullptr)
				lienzo = gcnew Bitmap(2880, 720, PixelFormat::Format32bppPArgb);
			Graphics^ mundo = Graphics::FromImage(lienzo);
			mundo->InterpolationMode = InterpolationMode::Bilinear;
			mundo->SmoothingMode = SmoothingMode::None;
			dibujarMundo(mundo);
			delete mundo;
			float visibleEditor = anchoPanel / escala;
			float srcEditor = camara;
			float anchoEditor = visibleEditor;
			if (srcEditor < 0) srcEditor = 0;
			if (srcEditor + anchoEditor > 2880.0f) anchoEditor = 2880.0f - srcEditor;
			if (anchoEditor < 1) anchoEditor = 1;
			g->DrawImage(lienzo, System::Drawing::RectangleF(offsetX, 0, anchoEditor * escala, (float)altoPanel),
				System::Drawing::RectangleF(srcEditor, 0, anchoEditor, 720), GraphicsUnit::Pixel);
			return;
		}

		//HAMP Explica: el granero ya esta pintado. Cada frame solo se corre
		// la ventana con decimales, y encima van los que se mueven.
		aplicarVisualTodos();
		Bitmap^ fijo = obtenerFondoCocido();
		float cam = camaraAntes + (camara - camaraAntes) * alfaDibujo;
		float visible = anchoPanel / escala;
		float maximo = (float)anchoMundo - visible;
		if (maximo < 0) maximo = 0;
		if (cam < 0) cam = 0;
		if (cam > maximo) cam = maximo;
		float srcW = visible;
		if (cam + srcW > (float)anchoMundo) srcW = (float)anchoMundo - cam;
		if (srcW < 1) srcW = 1;

		float altoMapa = altoMundo > 0 ? (float)altoMundo : 720.0f;
		if (enJones)
		{
			g->InterpolationMode = InterpolationMode::NearestNeighbor;
			g->PixelOffsetMode = PixelOffsetMode::Half;
		}
		else
		{
			g->InterpolationMode = InterpolationMode::HighQualityBilinear;
			g->PixelOffsetMode = PixelOffsetMode::HighQuality;
		}
		g->SmoothingMode = SmoothingMode::None;
		g->CompositingQuality = CompositingQuality::HighQuality;
		g->DrawImage(fijo, System::Drawing::RectangleF(offsetX, 0, srcW * escala, (float)altoPanel),
			System::Drawing::RectangleF(cam, 0, srcW, altoMapa), GraphicsUnit::Pixel);

		GraphicsState^ estado = g->Save();
		g->TranslateTransform(offsetX, 0);
		g->ScaleTransform(escala, escala);
		g->TranslateTransform(-cam, 0);
		g->InterpolationMode = InterpolationMode::Bilinear;
		g->PixelOffsetMode = PixelOffsetMode::Half;
		g->CompositingQuality = CompositingQuality::HighSpeed;
		dibujarVivos(g);
		g->Restore(estado);
		if (enJones && !getDerrota()) dibujarHudJones(g, anchoPanel, altoPanel);
	}

	int mundoX(int pantallaX)
	{
		if (escala <= 0.01f) return 0;
		float cam = camaraAntes + (camara - camaraAntes) * alfaDibujo;
		return (int)((pantallaX - offsetX) / escala + cam);
	}

	int mundoY(int pantallaY)
	{
		if (escala <= 0.01f) return 0;
		return (int)(pantallaY / escala);
	}

	void empezarArrastre(int mx, int my, bool grupo)
	{
		if (!editor) return;
		elegida = NULL;
		Escena* e = buscarEscena(escenaId);
		if (e == NULL) return;
		int mejorProf = -999999;
		for (int i = 0; i < (int)e->piezas.size(); i++)
		{
			Pieza& p = e->piezas[i];
			if (p.profundidad < 0) continue;
			System::Drawing::Rectangle destino(p.x, p.y, p.ancho, p.alto);
			if (p.puerta >= 0 && abiertas[p.puerta])
			{
				destino.X -= p.ancho / 2;
				destino.Width = p.ancho * 2;
			}
			if (mx < destino.X || my < destino.Y || mx >= destino.Right || my >= destino.Bottom) continue;
			Bitmap^ bmp = imagenPieza(p.archivo);
			if (p.puerta >= 0 && abiertas[p.puerta]) bmp = bmpPortonAbierto;
			if (bmp == nullptr) continue;
			int px = (mx - destino.X) * bmp->Width / destino.Width;
			int py = (my - destino.Y) * bmp->Height / destino.Height;
			if (px < 0 || py < 0 || px >= bmp->Width || py >= bmp->Height) continue;
			if (bmp->GetPixel(px, py).A <= 80) continue;
			if (p.profundidad >= mejorProf)
			{
				mejorProf = p.profundidad;
				elegida = &p;
			}
		}
		if (elegida != NULL)
		{
			arrastrando = true;
			grupoCompleto = grupo;
			ultimoRatonX = mx;
			ultimoRatonY = my;
		}
	}

	void arrastrar(int mx, int my)
	{
		if (!arrastrando || elegida == NULL) return;
		int dx = mx - ultimoRatonX;
		int dy = my - ultimoRatonY;
		ultimoRatonX = mx;
		ultimoRatonY = my;
		Escena* e = buscarEscena(escenaId);
		if (e == NULL) return;
		for (int i = 0; i < (int)e->piezas.size(); i++)
		{
			Pieza& p = e->piezas[i];
			if (&p != elegida && !(grupoCompleto && p.grupo == elegida->grupo)) continue;
			p.x += dx;
			p.y += dy;
			if (p.profundidad >= 0) p.profundidad += dy;
			if (p.colAncho > 0)
			{
				p.colX += dx;
				p.colY += dy;
			}
		}
	}

	void guardarPiezas()
	{
		if (!editor) return;
		Escena* e = buscarEscena(escenaId);
		if (e == NULL) return;
		string ruta = unir(unir(carpeta, "escenas"), e->id + ".csv");
		copiarArchivo(ruta, ruta + ".bak");
		ofstream out(ruta.c_str());
		if (!out)
		{
			aviso = "No se pudo guardar el CSV.";
			return;
		}
		out << "# grupo;nombre;imagen;x;y;ancho;alto;profundidad;colX;colY;colAncho;colAlto;puerta\n";
		for (int i = 0; i < (int)e->piezas.size(); i++)
		{
			Pieza& p = e->piezas[i];
			out << p.grupo << ";" << p.nombre << ";" << p.archivo << ";";
			out << p.x << ";" << p.y << ";" << p.ancho << ";" << p.alto << ";";
			out << p.profundidad << ";" << p.colX << ";" << p.colY << ";";
			out << p.colAncho << ";" << p.colAlto << ";" << p.puerta << "\n";
		}
		aviso = "Piezas guardadas junto al ejecutable. Copia anterior .bak.";
	}
#include "capitulo_metodos.inl"
#include "nivel23_metodos.inl"
#include "nivel3_final.inl"
#include "nivel2_jones.inl"
};
