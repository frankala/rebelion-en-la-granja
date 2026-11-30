#pragma once
#include "Sprite.h"

//HAMP Explica: Jones planta los pies y apunta antes de disparar.
class Granjero : public Sprite
{
private:
	Direccion mirada;
	int vidas;
	int proximoDisparo;
	int retroceso;
	int golpeMs;
	int reloj;
	int disparoEn;
	float anguloEscopeta;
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
		disparoEn = 0;
		anguloEscopeta = 0;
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
	int tiempoRetroceso() const { return retroceso; }
	int filaEscopeta() { return filaRumbo(); }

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

	bool apuntando() const { return disparoEn > 0; }

	void prepararEscopeta(int ahora, int objetivoX, int objetivoY)
	{
		if (vidas <= 0 || apuntando() || enGolpe() || enRetroceso() || ahora < proximoDisparo) return;
		mirarA(objetivoX, objetivoY);
		anguloEscopeta = atan2f((float)(objetivoY - getPieY()), (float)(objetivoX - getPieX()));
		disparoEn = ahora + 510;
	}

	bool soltarEscopeta(int ahora, float& angulo)
	{
		if (vidas <= 0 || !apuntando() || ahora < disparoEn) return false;
		disparoEn = 0;
		proximoDisparo = ahora + 2050;
		retroceso = 260;
		angulo = anguloEscopeta;
		return true;
	}


	void recibirDano()
	{
		if (vidas <= 0) return;
		vidas--;
		golpeMs = 0;
		disparoEn = 0;
	}

	void prepararCuadro()
	{
		int fila = filaRumbo();
		if (apuntando() || enGolpe() || retroceso > 0) fila += 4;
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
