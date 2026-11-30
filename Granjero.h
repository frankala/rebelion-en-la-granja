#pragma once
#include "Sprite.h"

//HAMP Explica: Jones camina hacia Boxer, dispara en ocho sentidos y aguanta tres golpes.
class Granjero : public Sprite
{
private:
	Direccion mirada;
	int vidas;
	int proximoDisparo;
	int retroceso;
	int golpeMs;
	int reloj;
	int proximoCono;
	bool caminando;

	void elegirFila() override
	{
		indiceY = filaRumbo();
	}

	int filaRumbo()
	{
		if (mirada == Arriba) return 1;
		if (mirada == Izquierda) return 2;
		if (mirada == Derecha) return 3;
		return 0;
	}

public:
	Granjero(int pieX, int pieY, int vidas) : Sprite(0, 0, 760, 760, 8, 8)
	{
		mirada = Abajo;
		this->vidas = vidas;
		proximoDisparo = 900;
		retroceso = 0;
		golpeMs = 9999;
		reloj = 0;
		proximoCono = 700;
		caminando = false;
		altoCelda = 256;
		lineaPie = 235;
		indiceX = 0;
		indiceY = 0;
		ponerPies(pieX, pieY);
		anclar();
	}

	int getVidas() { return vidas; }
	bool estaVivo() { return vidas > 0; }
	bool enGolpe() { return golpeMs < (vidas <= 0 ? 490 : 235); }

	void setProximo(int valor) { proximoDisparo = valor; }
	void setCaminando(bool valor) { caminando = valor; }
	bool enRetroceso() { return retroceso > 0; }

	void mirar(Direccion rumbo)
	{
		if (vidas <= 0 || rumbo == Ninguno) return;
		mirada = rumbo;
	}

	void mirarA(int px, int py)
	{
		if (vidas <= 0) return;
		int dx = px - getPieX();
		int dy = py - getPieY();
		int ax = dx < 0 ? -dx : dx;
		int ay = dy < 0 ? -dy : dy;
		if (ax == 0 && ay == 0) return;
		if (ax >= ay) mirada = dx < 0 ? Izquierda : Derecha;
		else mirada = dy < 0 ? Arriba : Abajo;
	}

	bool quererDisparar(int ahora)
	{
		if (vidas <= 0) return false;
		if (ahora < proximoDisparo) return false;
		proximoDisparo = ahora + 3100;
		retroceso = 260;
		return true;
	}

	//HAMP Explica: entre las rafagas, Jones suelta un tiro hacia Boxer.
	bool quererApuntar(int ahora)
	{
		if (vidas <= 0) return false;
		if (ahora < proximoCono) return false;
		proximoCono = ahora + 2200;
		return true;
	}

	void recibirDano()
	{
		if (vidas <= 0) return;
		vidas--;
		golpeMs = 0;
	}

	void prepararCuadro()
	{
		int fila = filaRumbo();
		if (enGolpe() || retroceso > 0) fila += 4;
		int col = 0;
		if (enGolpe()) col = golpeMs / 64;
		else if (retroceso > 0) col = (260 - retroceso) / 36;
		else if (caminando) col = (reloj / 90) % 8;
		if (col < 0) col = 0;
		if (col > 7) col = 7;
		indiceX = col;
		indiceY = fila;
	}

	void mover(Direccion tecla, int limiteAncho, int limiteAlto) override
	{
		(void)tecla;
		(void)limiteAncho;
		(void)limiteAlto;
		int ms = Sprite::milisegundos;
		if (ms < 1) ms = 30;
		reloj += ms;
		if (golpeMs < 9999) golpeMs += ms;
		if (retroceso > 0)
		{
			retroceso -= ms;
			if (retroceso < 0) retroceso = 0;
		}
		dx = 0;
		dy = 0;
	}
};
