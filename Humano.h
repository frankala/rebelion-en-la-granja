#pragma once
#include "Sprite.h"
#include <cmath>

// El patrullero camina en un eje y se detiene para lanzar una botella.
class Humano : public Sprite
{
private:
	int eje;
	int minMarcha;
	int maxMarcha;
	int sentido;
	Direccion tiro;
	Direccion mirada;
	int vidas;
	int proximoLanzamiento;
	int lanzamientoMs;
	bool botellaSoltada;
	static const int duracionLanzamiento = 720;
	static const int marcaSoltarBotella = 450;
	int golpeMs;
	float empujeX;
	float empujeY;
	int reloj;
	bool alerta;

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
	Humano(int pieX, int pieY, int eje, int minMarcha, int maxMarcha, int sentido, Direccion mirada, Direccion tiro, int vidas)
		: Sprite(0, 0, 620, 620, 8, 8)
	{
		this->eje = eje;
		this->minMarcha = minMarcha;
		this->maxMarcha = maxMarcha;
		this->sentido = sentido;
		this->mirada = mirada;
		this->tiro = tiro;
		this->vidas = vidas;
		proximoLanzamiento = 900;
		lanzamientoMs = -1;
		botellaSoltada = false;
		golpeMs = 9999;
		empujeX = 0;
		empujeY = 0;
		reloj = 0;
		alerta = false;
		altoCelda = 256;
		lineaPie = 235;
		indiceX = 0;
		indiceY = filaRumbo();
		ponerPies(pieX, pieY);
		anclar();
	}

	int getVidas() { return vidas; }
	bool estaVivo() { return vidas > 0; }
	Direccion getTiro() { return tiro; }
	bool enGolpe() { return golpeMs < (vidas <= 0 ? 490 : 235); }

	void setProximo(int valor) { proximoLanzamiento = valor; }

	//HAMP Explica: si Boxer queda cerca de su calle, el patrullero se gira y lo sigue en su eje.
	void encarar(int px, int py)
	{
		if (vidas <= 0 || enGolpe()) return;
		int aLoLargo = eje == 0 ? px - getPieX() : py - getPieY();
		int alCostado = eje == 0 ? py - getPieY() : px - getPieX();
		if (alCostado < 0) alCostado = -alCostado;
		int largo = aLoLargo < 0 ? -aLoLargo : aLoLargo;
		alerta = alCostado < 320 && largo < 1500 && largo > 30;
		if (!alerta || lanzamientoMs >= 0) return;
		sentido = aLoLargo > 0 ? 1 : -1;
		if (eje == 0) mirada = sentido < 0 ? Izquierda : Derecha;
		else mirada = sentido < 0 ? Arriba : Abajo;
		tiro = mirada;
	}

	bool soltarBotella(int ahora)
	{
		if (vidas <= 0 || enGolpe()) return false;
		if (lanzamientoMs >= 0)
		{
			if (botellaSoltada || lanzamientoMs < marcaSoltarBotella) return false;
			botellaSoltada = true;
			return true;
		}
		if (ahora < proximoLanzamiento) return false;
		proximoLanzamiento = ahora + (alerta ? 1500 : 2500);
		mirada = tiro;
		lanzamientoMs = 0;
		botellaSoltada = false;
		return false;
	}

	void recibirDano(float golpeX, float golpeY)
	{
		if (vidas <= 0) return;
		vidas--;
		golpeMs = 0;
		lanzamientoMs = -1;
		float largo = sqrtf(golpeX * golpeX + golpeY * golpeY);
		empujeX = largo > 0.01f ? golpeX / largo : 0.0f;
		empujeY = largo > 0.01f ? golpeY / largo : 0.0f;
	}

	void pasoDeImpacto(int& px, int& py)
	{
		float impulso = golpeMs < 180 ? 30.0f * (180 - golpeMs) / 180.0f : 0.0f;
		px = (int)roundf(empujeX * impulso);
		py = (int)roundf(empujeY * impulso);
		if (vidas <= 0) return;
		// Tras recuperarse, el patrullero sigue en su carril.
		if (eje == 0)
		{
			int x = getPieX();
			if (x + px < minMarcha) px = minMarcha - x;
			else if (x + px > maxMarcha) px = maxMarcha - x;
			py = 0;
		}
		else
		{
			int y = getPieY();
			if (y + py < minMarcha) py = minMarcha - y;
			else if (y + py > maxMarcha) py = maxMarcha - y;
			px = 0;
		}
	}

	float inclinacionImpacto()
	{
		if (!enGolpe()) return 0.0f;
		float signo = (fabsf(empujeX) > 0.01f ? empujeX : empujeY) < 0.0f ? -1.0f : 1.0f;
		if (vidas > 0) return signo * 22.0f * (235 - golpeMs) / 235.0f;
		float caida = golpeMs < 280 ? golpeMs / 280.0f : 1.0f;
		return signo * (12.0f + 70.0f * caida);
	}

	void prepararCuadro()
	{
		int fila = filaRumbo();
		if (lanzamientoMs >= 0)
		{
			fila += 4;
			indiceX = lanzamientoMs * 8 / duracionLanzamiento;
		}
		else if (enGolpe())
		{
			fila += 4;
			indiceX = 7;
		}
		else indiceX = vidas > 0 ? (reloj / 95) % 8 : 0;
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
		if (lanzamientoMs >= 0)
		{
			lanzamientoMs += ms;
			if (lanzamientoMs >= duracionLanzamiento)
				lanzamientoMs = botellaSoltada ? -1 : duracionLanzamiento - 1;
		}
		if (vidas <= 0 || enGolpe() || lanzamientoMs >= 0)
		{
			dx = 0;
			dy = 0;
			return;
		}

		int paso = 16;
		int coord = eje == 0 ? getPieX() : getPieY();
		int siguiente = coord + sentido * paso;
		if (siguiente < minMarcha || siguiente > maxMarcha)
		{
			if (!alerta)
			{
				sentido = -sentido;
				if (eje == 0) mirada = sentido < 0 ? Izquierda : Derecha;
				else mirada = sentido < 0 ? Arriba : Abajo;
			}
			dx = 0;
			dy = 0;
			return;
		}
		if (eje == 0)
		{
			ponerPies(siguiente, getPieY());
			dx = sentido;
			dy = 0;
		}
		else
		{
			ponerPies(getPieX(), siguiente);
			dx = 0;
			dy = sentido;
		}
	}
};
