#pragma once
#include "Sprite.h"

//HAMP Explica: jugador del nivel 2. La hoja 4x8 tiene una fila por rumbo
// y ocho columnas. Abajo, arriba, izquierda y derecha.
class Boxer : public Sprite
{
private:
	Direccion mirada;
	int vidas;
	int invulnerable;
	int ataque;
	int ataqueMs;
	bool eventoHecho;
	int ataqueEvento;
	bool caminando;
	int herraduras;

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
	Boxer(int pieX, int pieY, Direccion mira, int vidas) : Sprite(0, 0, 640, 640, 4, 8)
	{
		this->vidas = vidas;
		mirada = mira;
		invulnerable = 0;
		ataque = 0;
		ataqueMs = 0;
		eventoHecho = false;
		ataqueEvento = 0;
		caminando = false;
		herraduras = 4;
		altoCelda = 512;
		lineaPie = 470;
		indiceX = 0;
		indiceY = filaRumbo();
		ponerPies(pieX, pieY);
		anclar();
	}

	void elegirMirada(Direccion tecla)
	{
		if (ataque != 0) return;
		if (tecla == Abajo || tecla == Arriba || tecla == Izquierda || tecla == Derecha)
			mirada = tecla;
	}

	void setCaminando(bool valor) { caminando = valor; }
	bool getCaminando() { return caminando; }
	Direccion getMirada() { return mirada; }
	int getVidas() { return vidas; }
	int getHerraduras() { return herraduras; }
	void setHerraduras(int n)
	{
		herraduras = n;
		if (herraduras < 0) herraduras = 0;
		if (herraduras > 4) herraduras = 4;
	}

	void gastarHerradura()
	{
		if (herraduras > 0) herraduras--;
	}

	void recogerHerradura()
	{
		if (herraduras < 4) herraduras++;
	}
	int getAtaque() { return ataque; }
	int getAtaqueMs() { return ataqueMs; }
	bool enAtaque() { return ataque != 0; }
	bool esInvulnerable() { return invulnerable > 0; }

	void empezarAtaque(int tipo)
	{
		if (ataque != 0 || vidas <= 0) return;
		if (tipo == 1 && herraduras <= 0) return;
		if (tipo != 1 && tipo != 2) return;
		ataque = tipo;
		ataqueMs = 0;
		eventoHecho = false;
		ataqueEvento = 0;
		indiceX = 0;
		caminando = false;
		dx = 0;
		dy = 0;
	}

	//HAMP Explica: indiceX recorre 0..7 y vuelve a 0. En la columna 4 sale el tiro.
	void tick(int ms)
	{
		if (ms < 1) ms = 1;
		if (invulnerable > 0)
		{
			invulnerable -= ms;
			if (invulnerable < 0) invulnerable = 0;
		}
		if (caminando && ataque == 0) animarPaso();
		else if (ataque == 0)
		{
			indiceX = 0;
			ticksPaso = 0;
		}
		if (ataque == 0) return;
		ataqueMs += ms;
		int paso = ataqueMs / 60;
		if (paso > 7) paso = 7;
		indiceX = paso;
		if (!eventoHecho && paso >= 4)
		{
			eventoHecho = true;
			ataqueEvento = ataque;
		}
		if (ataqueMs >= 480)
		{
			ataque = 0;
			ataqueMs = 0;
			indiceX = 0;
		}
	}

	int consumirEvento()
	{
		int tipo = ataqueEvento;
		ataqueEvento = 0;
		return tipo;
	}

	void recibirDano()
	{
		if (vidas <= 0 || invulnerable > 0) return;
		vidas--;
		invulnerable = 1000;
	}

	void vectorMirada(float& vx, float& vy)
	{
		vx = 0;
		vy = 0;
		if (mirada == Derecha) vx = 1;
		else if (mirada == Izquierda) vx = -1;
		else if (mirada == Abajo) vy = 1;
		else if (mirada == Arriba) vy = -1;
	}

	//HAMP Explica: quieto queda en la columna 0. Cada rumbo es una sola fila.
	void prepararCuadro(int reloj)
	{
		(void)reloj;
		indiceY = filaRumbo();
		if (ataque != 0)
		{
			int paso = ataqueMs / 60;
			if (paso > 7) paso = 7;
			indiceX = paso;
			return;
		}
		if (!caminando) indiceX = 0;
	}

	bool parpadea(int reloj)
	{
		if (invulnerable <= 0) return false;
		return ((reloj / 95) % 2) == 0;
	}

	void mover(Direccion tecla, int limiteAncho, int limiteAlto) override
	{
		(void)tecla;
		(void)limiteAncho;
		(void)limiteAlto;
	}
};
