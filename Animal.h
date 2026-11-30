#pragma once
#include "Sprite.h"
// SI TE PREGUNTAN: un animal del corral. No hay clase Gallina ni Vaca:
// Los CSV de animales indican su nombre y el corral donde empiezan.
// Al abrir su porton, avisarPuerta lo suelta y camina la ruta hasta Esperar.
// Estados: Encerrado, SalirCorral, IrPuerta, CruzarPuerta,
// EntrarPodio, IrPosicion, Esperar. getLlego es true solo en Esperar.
#include <vector>
#include <string>
using namespace std;

//HAMP Explica: un animal encerrado. Al abrir su porton camina al podio.
// Los estados siguen el encargo: Encerrado, SalirCorral, IrPuerta,
// CruzarPuerta, EntrarPodio, IrPosicion y Esperar.
enum EstadoAnimal
{
	Encerrado,
	SalirCorral,
	IrPuerta,
	CruzarPuerta,
	EntrarPodio,
	IrPosicion,
	Esperar
};

struct PuntoRuta
{
	int x;
	int y;
};

class Animal : public Sprite
{
private:
	int id;
	int corral;
	string nombre;
	string escena;
	EstadoAnimal estado;
	int filaAbajo, filaArriba, filaIzquierda, filaDerecha;
	int miraFila;
	int esperaSalir;
	int esperaInicial;
	bool puertaAbierta;
	bool liberado;
	bool detenido;
	bool tieneMeta;
	int metaX, metaY;
	int indiceRuta;
	int paseo;
	vector<PuntoRuta> rutaCorrales;
	vector<PuntoRuta> rutaPodio;
	vector<PuntoRuta> cruceSalida;
	vector<PuntoRuta> cruceEntrada;

	void elegirFila() override
	{
		if (dy < 0) indiceY = filaArriba;
		else if (dy > 0) indiceY = filaAbajo;
		else if (dx < 0) indiceY = filaIzquierda;
		else if (dx > 0) indiceY = filaDerecha;
	}

	//HAMP Explica: 0 abajo, 1 arriba, 2 izquierda, 3 derecha. Es la fila del PNG.
	void aplicarMirada()
	{
		if (miraFila == 1) indiceY = filaArriba;
		else if (miraFila == 2) indiceY = filaIzquierda;
		else if (miraFila == 3) indiceY = filaDerecha;
		else indiceY = filaAbajo;
	}

	void fijarMeta(int px, int py)
	{
		metaX = px;
		metaY = py;
		tieneMeta = true;
	}

	//HAMP Explica: si el tramo se acabo, pasa al estado siguiente
	// y deja lista la proxima meta. True si ya hay un punto.
	bool tomarSiguiente()
	{
		if (estado == SalirCorral || estado == IrPuerta)
		{
			if (indiceRuta >= (int)rutaCorrales.size())
			{
				estado = CruzarPuerta;
				indiceRuta = 0;
			}
			else
			{
				fijarMeta(rutaCorrales[indiceRuta].x, rutaCorrales[indiceRuta].y);
				return true;
			}
		}

		if (estado == CruzarPuerta)
		{
			if (indiceRuta >= (int)cruceSalida.size())
			{
				escena = "podio";
				if (cruceEntrada.size() > 0)
					ponerPies(cruceEntrada[0].x, cruceEntrada[0].y + (id % 4) * 12);
				estado = EntrarPodio;
				indiceRuta = 1;
				if ((int)cruceEntrada.size() <= 1)
				{
					estado = IrPosicion;
					indiceRuta = 0;
				}
			}
			else
			{
				fijarMeta(cruceSalida[indiceRuta].x, cruceSalida[indiceRuta].y);
				return true;
			}
		}

		if (estado == EntrarPodio)
		{
			if (indiceRuta >= (int)cruceEntrada.size())
			{
				estado = IrPosicion;
				indiceRuta = 0;
			}
			else
			{
				fijarMeta(cruceEntrada[indiceRuta].x, cruceEntrada[indiceRuta].y);
				return true;
			}
		}

		if (estado == IrPosicion)
		{
			if (indiceRuta >= (int)rutaPodio.size())
			{
				estado = Esperar;
				tieneMeta = false;
				indiceX = 0;
				dx = 0;
				dy = 0;
				if (rutaPodio.size() > 0)
				{
					PuntoRuta ult = rutaPodio[rutaPodio.size() - 1];
					ponerPies(ult.x, ult.y);
				}
				return false;
			}
			fijarMeta(rutaPodio[indiceRuta].x, rutaPodio[indiceRuta].y);
			return true;
		}

		return false;
	}

public:
	Animal(int id, string nombre, int corral, int pieX, int pieY, int ancho, int alto,
		int filaAbajo, int filaArriba, int filaIzquierda, int filaDerecha, int linea, int mira)
		: Sprite(0, 0, ancho, alto, 4, 4)
	{
		this->id = id;
		this->nombre = nombre;
		this->corral = corral;
		escena = "corrales";
		estado = Encerrado;
		this->filaAbajo = filaAbajo;
		this->filaArriba = filaArriba;
		this->filaIzquierda = filaIzquierda;
		this->filaDerecha = filaDerecha;
		miraFila = mira;
		if (miraFila < 0 || miraFila > 3) miraFila = 0;
		altoCelda = 384;
		lineaPie = linea;
		if (lineaPie <= 0) lineaPie = 350;
		//HAMP Explica: en una jaula hay varios del mismo tipo.
		// Se escalonan un instante para no salir todos encima.
		if (esCerdo()) velocidad = 6;
		else velocidad = 4;
		esperaInicial = 2 + (id % 3) * 6;
		esperaSalir = esperaInicial;
		puertaAbierta = false;
		liberado = false;
		detenido = false;
		tieneMeta = false;
		metaX = pieX;
		metaY = pieY;
		indiceRuta = 0;
		paseo = id * 17;
		indiceX = 0;
		aplicarMirada();
		ponerPies(pieX, pieY);
		anclar();
	}

	void agregarCorrales(int px, int py)
	{
		PuntoRuta p;
		p.x = px;
		p.y = py;
		rutaCorrales.push_back(p);
	}

	void agregarPodio(int px, int py)
	{
		PuntoRuta p;
		p.x = px;
		p.y = py;
		rutaPodio.push_back(p);
	}

	void colocarEnPodio()
	{
		if (estado == Esperar && escena == "podio") return;
		escena = "podio";
		estado = Esperar;
		liberado = true;
		tieneMeta = false;
		dx = 0;
		dy = 0;
		indiceX = 0;
		if (rutaPodio.size() > 0)
		{
			PuntoRuta ult = rutaPodio[rutaPodio.size() - 1];
			ponerPies(ult.x, ult.y);
		}
		aplicarMirada();
		anclar();
	}

	void fijarCruce(vector<PuntoRuta> salida, vector<PuntoRuta> entrada)
	{
		cruceSalida = salida;
		cruceEntrada = entrada;
	}

	void avisarPuerta(bool abierta) { puertaAbierta = abierta; }
	void setDetenido(bool valor) { detenido = valor; }

	int getId() { return id; }
	int getCorral() { return corral; }
	string getNombre() { return nombre; }
	bool esCerdo() const { return nombre == "Cerdito" || nombre == "Bola de Nieve" || nombre == "Napoleon"; }
	string getEscena() { return escena; }
	EstadoAnimal getEstado() { return estado; }
	bool getLiberado() { return liberado; }
	bool getLlego() { return estado == Esperar; }
	bool enCamino() { return estado != Encerrado && estado != Esperar; }

	// En el podio, un tramo corto. Quieto: se queda en su sitio y mira al frente.
	void animarEspera(bool quieto, int casaX, int casaY)
	{
		if (estado != Esperar) return;
		paseo++;
		int tx = casaX;
		int ty = casaY;
		if (!quieto)
		{
			int paso = (paseo / 70) % 4;
			if (paso == 0) tx = casaX - 28;
			else if (paso == 1) ty = casaY - 18;
			else if (paso == 2) tx = casaX + 28;
			else ty = casaY + 12;
		}
		if (caminarHacia(tx, ty))
		{
			dx = 0;
			dy = 0;
			mirarAtlas(0);
		}
	}

	void mover(Direccion tecla, int limiteAncho, int limiteAlto) override
	{
		(void)tecla;
		(void)limiteAncho;
		(void)limiteAlto;

		if (estado == Encerrado)
		{
			dx = 0;
			dy = 0;
			indiceX = 0;
			aplicarMirada();
			if (puertaAbierta)
			{
				if (esperaSalir > 0) esperaSalir--;
				else
				{
					estado = SalirCorral;
					indiceRuta = 0;
					tieneMeta = false;
					tomarSiguiente();
				}
			}
			else esperaSalir = esperaInicial;
			return;
		}

		if (estado == Esperar)
		{
			dx = 0;
			dy = 0;
			indiceX = 0;
			mirarAtlas(0);
			return;
		}

		//HAMP Explica: si hay otro animal delante, espera un tick sin perder la ruta.
		if (detenido)
		{
			indiceX = 0;
			dx = 0;
			dy = 0;
			return;
		}

		if (!tieneMeta) tomarSiguiente();
		if (!tieneMeta) return;

		if (caminarHacia(metaX, metaY))
		{
			tieneMeta = false;
			indiceRuta++;
			if (getPieY() >= 450 && (estado == SalirCorral || estado == IrPuerta))
			{
				liberado = true;
				if (estado == SalirCorral) estado = IrPuerta;
			}
			tomarSiguiente();
		}
	}
};
