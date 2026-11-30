	Bitmap^ cargarPng(const string& nombre)
	{
		for (int i = 0; i < (int)pngs.size(); i++)
			if (pngs[i].nombre == nombre) return pngs[i].bmp;
		PngGuardado guardado;
		guardado.nombre = nombre;
		guardado.bmp = nullptr;
		try
		{
			System::String^ ruta = gcnew System::String(unir(carpetaAssets, nombre).c_str());
			if (System::IO::File::Exists(ruta)) guardado.bmp = gcnew Bitmap(ruta);
		}
		catch (System::Exception^) {}
		if (static_cast<Bitmap^>(guardado.bmp) == nullptr) guardado.bmp = bmpPaja;
		pngs.push_back(guardado);
		return pngs[(int)pngs.size() - 1].bmp;
	}

	void borrarProyectiles()
	{
		for (int i = 0; i < (int)proyectiles.size(); i++) delete proyectiles[i];
		proyectiles.clear();
		efectos.clear();
	}

	void borrarEnemigos()
	{
		for (int i = 0; i < (int)humanos.size(); i++) delete humanos[i];
		humanos.clear();
		if (granjero != NULL)
		{
			delete granjero;
			granjero = NULL;
		}
	}

	Direccion rumboTexto(const string& s)
	{
		if (s == "Arriba") return Arriba;
		if (s == "Izquierda") return Izquierda;
		if (s == "Derecha") return Derecha;
		return Abajo;
	}

	void vectorDe(Direccion d, float& vx, float& vy)
	{
		vx = 0;
		vy = 0;
		if (d == Derecha) vx = 1;
		else if (d == Izquierda) vx = -1;
		else if (d == Abajo) vy = 1;
		else if (d == Arriba) vy = -1;
	}

	void cargarAcceso()
	{
		accesoX = 5139;
		accesoY = 1050;
		accesoAncho = 339;
		accesoAlto = 76;
		string errorAntes = error;
		vector<string> lineas;
		if (!leerLineas(unir(carpeta, "acceso_piso2.csv"), lineas))
		{
			error = errorAntes;
			return;
		}
		error = errorAntes;
		for (int i = 0; i < (int)lineas.size(); i++)
		{
			if (lineas[i].size() == 0 || lineas[i][0] == '#') continue;
			vector<string> c = columnas(lineas[i]);
			if (c.size() < 6) continue;
			accesoX = aEntero(c[2]);
			accesoY = aEntero(c[3]);
			accesoAncho = aEntero(c[4]);
			accesoAlto = aEntero(c[5]);
			return;
		}
	}

	void entrarPiso(int piso, int vidas, bool reponerHerraduras = false)
	{
		string id = piso == 2 ? "jones_piso2" : "jones_piso1";
		Escena* e = buscarEscena(id);
		if (e == NULL) return;
		pisoJones = piso;
		escenaId = id;
		fondoCocidoId = "";
		cortarCamara = true;
		borrarProyectiles();
		borrarEnemigos();
		relojCombate = 0;
		derrota = false;
		causaCaida = CausaCaida::Ninguna;
		victoria = false;
		anchoMundo = 5760;
		altoMundo = 2880;

		string errorAntes = error;
		vector<string> lineas;
		if (!leerLineas(unir(carpeta, "patrullas.csv"), lineas))
		{
			error = errorAntes;
			aviso = "Faltan las patrullas del nivel 2.";
			return;
		}
		error = errorAntes;

		int orden = 0;
		for (int i = 0; i < (int)lineas.size(); i++)
		{
			if (lineas[i].size() == 0 || lineas[i][0] == '#') continue;
			vector<string> c = columnas(lineas[i]);
			if (c.size() < 10) continue;
			if (aEntero(c[0]) != piso) continue;
			int px = aEntero(c[2]);
			int py = aEntero(c[3]);
			int vidasEnemigo = aEntero(c[9]);
			if (c[1] == "jones")
			{
				granjero = new Granjero(px, py, vidasEnemigo);
				granjero->setProximo(900 + orden * 540);
			}
			else
			{
				int eje = c[4] == "Y" ? 1 : 0;
				int minMarcha = aEntero(c[5]);
				int maxMarcha = aEntero(c[6]);
				Direccion mira = rumboTexto(c[7]);
				int sentido = 1;
				if (mira == Izquierda || mira == Arriba) sentido = -1;
				Humano* h = new Humano(px, py, eje, minMarcha, maxMarcha, sentido, mira, rumboTexto(c[8]), vidasEnemigo);
				h->setProximo(900 + orden * 540);
				humanos.push_back(h);
			}
			orden++;
		}

		int herradurasAntes = RebelionGranja::ParametrosJuego::Valor(RebelionGranja::AjusteJuego::Herraduras);
		if (boxer != NULL)
		{
			if (!reponerHerraduras) herradurasAntes = boxer->getHerraduras();
			delete boxer;
		}
		Direccion miraBoxer = piso == 2 ? Izquierda : Derecha;
		boxer = new Boxer(e->spawnX, e->spawnY, miraBoxer, vidas);
		boxer->setHerraduras(herradurasAntes);
		if (piso == 1) colocarPildoraJones();
		aviso = piso == 2 ? "Dormitorio de Jones. Espacio lanza. Q golpea." : "Encuentra la pildora de la taberna antes de subir.";
	}

	bool huellaBloqueada(int px, int py)
	{
		return bloqueado(System::Drawing::Rectangle(px - 100, py - 36, 200, 72), false);
	}

	void colocarPildoraJones()
	{
		static const int posibles[][2] = {
			{915, 1530}, {1050, 2380}, {1935, 1460}, {2820, 1890},
			{3450, 1215}, {3500, 2540}, {4500, 1315}, {4720, 2350}
		};
		vector<pair<int, int>> libres;
		for (const auto& lugar : posibles)
			if (!huellaBloqueada(lugar[0], lugar[1])) libres.emplace_back(lugar[0], lugar[1]);

		if (libres.empty())
		{
			pildoraJonesX = boxer->getPieX();
			pildoraJonesY = boxer->getPieY();
		}
		else
		{
			size_t indice = rand() % libres.size();
			if (libres.size() > 1 && libres[indice].first == pildoraJonesX && libres[indice].second == pildoraJonesY)
				indice = (indice + 1) % libres.size();
			pildoraJonesX = libres[indice].first;
			pildoraJonesY = libres[indice].second;
		}
		pildoraHallada = false;
	}

	bool puedeRecogerPildoraJones()
	{
		return pisoJones == 1 && !pildoraHallada && !derrota && pildoraJonesX > 0
			&& cercaDeBoxer((float)pildoraJonesX, (float)pildoraJonesY, 144.0f);
	}

	void recogerPildoraJones()
	{
		if (!puedeRecogerPildoraJones()) return;
		pildoraHallada = true;
		aviso = "Boxer guarda la pildora. Ya puede subir cuando venza a los patrulleros.";
		fxPendiente = "fx_llave.wav";
	}

	void moverBoxer(Direccion tecla)
	{
		if (boxer == NULL) return;
		boxer->elegirMirada(tecla);
		int dx = 0;
		int dy = 0;
		if (tecla == Izquierda) dx = -1;
		if (tecla == Derecha) dx = 1;
		if (tecla == Arriba) dy = -1;
		if (tecla == Abajo) dy = 1;
		if (dx == 0 && dy == 0)
		{
			boxer->setCaminando(false);
			return;
		}
		int avance = (dx != 0 && dy != 0) ? 28 : 40;
		int px = boxer->getPieX();
		int py = boxer->getPieY();
		bool camino = false;
		if (deslizar(px, py, dx, 0, avance)) camino = true;
		if (deslizar(px, py, 0, dy, avance)) camino = true;
		boxer->ponerPies(px, py);
		boxer->setCaminando(camino);
	}

	bool deslizar(int& px, int& py, int sx, int sy, int avance)
	{
		if (sx == 0 && sy == 0) return false;
		int paso = avance;
		while (paso >= 8)
		{
			if (!huellaBloqueada(px + sx * paso, py + sy * paso))
			{
				px += sx * paso;
				py += sy * paso;
				return true;
			}
			paso -= 8;
		}
		return false;
	}

	void sumarEfecto(float x, float y, int tipo)
	{
		Efecto e;
		e.x = x;
		e.y = y;
		e.tipo = tipo;
		e.hasta = relojCombate + (tipo == 1 ? 110 : 205);
		efectos.push_back(e);
	}

	void crearProyectil(float x, float y, float vx, float vy, Proyectil::Tipo tipo)
	{
		float largo = sqrtf(vx * vx + vy * vy);
		if (largo < 0.01f) return;
		vx /= largo;
		vy /= largo;
		float rapidez = 1.85f;
		if (tipo == Proyectil::Tipo::Herradura) rapidez = 2.2f;
		if (tipo == Proyectil::Tipo::Botella) rapidez = 1.15f;
		Proyectil* p = new Proyectil(x, y, vx * rapidez, vy * rapidez, tipo);
		if (p->esHerradura()) p->alcance = 680;
		p->anclar();
		proyectiles.push_back(p);
	}

	bool enAlcance(float px, float py, float vx, float vy)
	{
		if (boxer == NULL) return false;
		float dx = px - boxer->getPieX();
		float dy = py - boxer->getPieY();
		if (dx * vx + dy * vy < 0) return false;
		if (dx < 0) dx = -dx;
		if (dy < 0) dy = -dy;
		return dx <= 580.0f && dy <= 320.0f;
	}

	void aplicarGolpe()
	{
		if (boxer == NULL) return;
		float vx, vy;
		boxer->vectorMirada(vx, vy);
		for (int i = 0; i < (int)humanos.size(); i++)
		{
			if (!humanos[i]->estaVivo()) continue;
			if (enAlcance((float)humanos[i]->getPieX(), (float)humanos[i]->getPieY(), vx, vy))
				humanos[i]->recibirDano(vx, vy);
		}
		if (granjero != NULL && granjero->estaVivo() && enAlcance((float)granjero->getPieX(), (float)granjero->getPieY(), vx, vy))
			granjero->recibirDano();
		for (int i = 0; i < (int)proyectiles.size(); i++)
		{
			if (!proyectiles[i]->activa || proyectiles[i]->esHerradura()) continue;
			if (enAlcance(proyectiles[i]->x, proyectiles[i]->y, vx, vy)) proyectiles[i]->activa = false;
		}
		sumarEfecto((float)boxer->getPieX() + vx * 328.0f, (float)boxer->getPieY() + vy * 116.0f - 176.0f, 0);
	}

	static float anguloPerdigon(float centro, int i) { return centro + (i - 2) * 0.14f; }

	void atacarEnemigos()
	{
		for (int i = 0; i < (int)humanos.size(); i++)
		{
			if (!humanos[i]->soltarBotella(relojCombate)) continue;
			float vx, vy;
			vectorDe(humanos[i]->getTiro(), vx, vy);
			crearProyectil((float)humanos[i]->getPieX() + vx * 188.0f, (float)humanos[i]->getPieY() + vy * 96.0f, vx, vy, Proyectil::Tipo::Botella);
		}
		if (granjero == NULL || !granjero->estaVivo() || boxer == NULL) return;
		granjero->prepararEscopeta(relojCombate, boxer->getPieX(), boxer->getPieY());
		float centro;
		if (!granjero->soltarEscopeta(relojCombate, centro)) return;
		float x = (float)granjero->getPieX(), y = (float)granjero->getPieY();
		for (int i = 0; i < 5; ++i)
		{
			float a = anguloPerdigon(centro, i);
			crearProyectil(x, y, cosf(a), sinf(a), Proyectil::Tipo::Bala);
		}
		fxPendiente = "fx_disparo.wav";
	}


	void dejarHerradura(Proyectil* p)
	{
		p->enPiso = true;
		p->vx = 0;
		p->vy = 0;
		p->edad = 0;
		p->xAntes = p->x;
		p->yAntes = p->y;
		p->verX = p->x;
		p->verY = p->y;
	}

	bool cercaDeBoxer(float x, float y, float radio)
	{
		if (boxer == NULL) return false;
		float dx = boxer->getPieX() - x;
		float dy = boxer->getPieY() - y;
		return dx * dx + dy * dy <= radio * radio;
	}

	void moverProyectiles()
	{
		for (int i = 0; i < (int)proyectiles.size(); i++)
		{
			Proyectil* p = proyectiles[i];
			if (!p->activa) continue;
			if (p->enPiso)
			{
				p->edad += 30;
				if (p->edad > 7000) p->activa = false;
				else if (cercaDeBoxer(p->x, p->y, 184))
				{
					boxer->recogerHerradura();
					p->activa = false;
				}
				continue;
			}
			float xAntesPaso = p->x;
			float yAntesPaso = p->y;
			p->avanzar(30);
			if (p->tipo == Proyectil::Tipo::Bala)
			{
				float dx = p->x - xAntesPaso, dy = p->y - yAntesPaso;
				int tramos = System::Math::Max(1, (int)ceilf(sqrtf(dx * dx + dy * dy) / 11.0f));
				for (int n = 1; n <= tramos; ++n)
				{
					float t = (float)n / tramos, x = xAntesPaso + dx * t, y = yAntesPaso + dy * t;
					if (bloqueado(System::Drawing::Rectangle((int)x - 2, (int)y - 2, 4, 4), false))
					{
						p->activa = false;
						break;
					}
					if (boxer != NULL && fabsf(boxer->getPieX()-x)<151 && fabsf(boxer->getPieY()-y)<88)
					{
						if (!boxer->esInvulnerable())
						{
							boxer->recibirDano();
							if (boxer->getVidas() <= 0) causaCaida = CausaCaida::Jones;
							sumarEfecto((float)boxer->getPieX(), (float)boxer->getPieY()-176.0f, 0);
						}
						p->activa = false;
						break;
					}
				}
				if (p->edad >= 1080)p->activa = false;
				continue;
			}

			if (p->esHerradura())
			{
				float pasoX = p->x - xAntesPaso;
				float pasoY = p->y - yAntesPaso;
				p->recorrido += sqrtf(pasoX * pasoX + pasoY * pasoY);
			}
			if (bloqueado(System::Drawing::Rectangle((int)p->x - 2, (int)p->y - 2, 4, 4), false))
			{
				if (p->esHerradura())
				{
					p->x = xAntesPaso;
					p->y = yAntesPaso;
					dejarHerradura(p);
				}
				else p->activa = false;
				continue;
			}
			if (p->esHerradura() && p->alcance > 0 && p->recorrido >= p->alcance)
			{
				float pasoLargo = sqrtf((p->x - xAntesPaso) * (p->x - xAntesPaso) + (p->y - yAntesPaso) * (p->y - yAntesPaso));
				float sobra = p->recorrido - p->alcance;
				if (pasoLargo > 0.01f && sobra > 0.0f && sobra < pasoLargo)
				{
					float queda = (pasoLargo - sobra) / pasoLargo;
					p->x = xAntesPaso + (p->x - xAntesPaso) * queda;
					p->y = yAntesPaso + (p->y - yAntesPaso) * queda;
				}
				p->recorrido = p->alcance;
				dejarHerradura(p);
				continue;
			}
			if (p->esHerradura())
			{
				bool golpeo = false;
				for (int h = 0; h < (int)humanos.size(); h++)
				{
					if (!humanos[h]->estaVivo()) continue;
					float dx = humanos[h]->getPieX() - p->x;
					float dy = humanos[h]->getPieY() - p->y;
					if (dx < 0) dx = -dx;
					if (dy < 0) dy = -dy;
					if (dx < 196.0f && dy < 136.0f)
					{
						humanos[h]->recibirDano(p->vx, p->vy);
						sumarEfecto((float)humanos[h]->getPieX(), (float)humanos[h]->getPieY() - 232.0f, 0);
						dejarHerradura(p);
						golpeo = true;
						break;
					}
				}
				if (!golpeo && granjero != NULL && granjero->estaVivo())
				{
					float dx = granjero->getPieX() - p->x;
					float dy = granjero->getPieY() - p->y;
					if (dx < 0) dx = -dx;
					if (dy < 0) dy = -dy;
					if (dx < 196.0f && dy < 136.0f)
					{
						granjero->recibirDano();
						sumarEfecto((float)granjero->getPieX(), (float)granjero->getPieY() - 232.0f, 0);
						dejarHerradura(p);
					}
				}
			}
			else if (boxer != NULL && !boxer->esInvulnerable())
			{
				float dx = boxer->getPieX() - p->x;
				float dy = boxer->getPieY() - p->y;
				if (dx < 0) dx = -dx;
				if (dy < 0) dy = -dy;
				if (dx < 184.0f && dy < 116.0f)
				{
					boxer->recibirDano();
					if (boxer->getVidas() <= 0 && causaCaida == CausaCaida::Ninguna) causaCaida = CausaCaida::Botella;
					sumarEfecto((float)boxer->getPieX(), (float)boxer->getPieY() - 176.0f, 0);
					p->activa = false;
				}
			}
		}
		for (int i = 0; i < (int)proyectiles.size(); )
		{
			if (!proyectiles[i]->activa)
			{
				delete proyectiles[i];
				proyectiles.erase(proyectiles.begin() + i);
			}
			else i++;
		}
		for (int i = 0; i < (int)efectos.size(); )
		{
			if (efectos[i].hasta <= relojCombate) efectos.erase(efectos.begin() + i);
			else i++;
		}
	}

	int enemigosVivos()
	{
		int n = 0;
		for (int i = 0; i < (int)humanos.size(); i++)
			if (humanos[i]->estaVivo()) n++;
		if (granjero != NULL && granjero->estaVivo()) n++;
		return n;
	}

	bool enAcceso()
	{
		if (boxer == NULL) return false;
		int px = boxer->getPieX();
		int py = boxer->getPieY();
		return px >= accesoX && px < accesoX + accesoAncho && py >= accesoY && py < accesoY + accesoAlto;
	}

	void moverPatrullero(Humano* humano)
	{
		humano->encarar(boxer->getPieX(), boxer->getPieY());
		humano->mover(Ninguno, 2880, 720);
		if (!humano->enGolpe()) return;

		int empujeX, empujeY;
		humano->pasoDeImpacto(empujeX, empujeY);
		int x = humano->getPieX();
		int y = humano->getPieY();
		if (empujeX != 0 && !huellaBloqueada(x + empujeX, y)) x += empujeX;
		if (empujeY != 0 && !huellaBloqueada(x, y + empujeY)) y += empujeY;
		humano->ponerPies(x, y);
	}

	void pasoCombate(Direccion tecla)
	{
		if (boxer == NULL || derrota || victoria) return;
		if (esperaCine || !cortePedido.empty()) return;
		relojCombate += 30;
		boxer->tick(30);
		int evento = boxer->consumirEvento();
		if (evento == 1 && boxer->getHerraduras() > 0)
		{
			float vx, vy;
			boxer->vectorMirada(vx, vy);
			boxer->gastarHerradura();
			crearProyectil((float)boxer->getPieX() + vx * 440.0f, (float)boxer->getPieY() + vy * 256.0f, vx, vy, Proyectil::Tipo::Herradura);
		}
		else if (evento == 2) aplicarGolpe();

		if (!boxer->enAtaque() || boxer->getAtaqueMs() >= 240) moverBoxer(tecla);
		else boxer->setCaminando(false);

		for (int i = 0; i < (int)humanos.size(); i++)
			moverPatrullero(humanos[i]);
		if (granjero != NULL) granjero->mover(Ninguno, 2880, 720);
		atacarEnemigos();
		moverProyectiles();

		if (boxer->getVidas() <= 0)
		{
			derrota = true;
			return;
		}
		if (enemigosVivos() == 0)
		{
			for (int i = 0; i < (int)humanos.size(); i++)
				if (humanos[i]->enGolpe()) return;
			if (pisoJones == 2)
			{
				victoria = true;
				aviso = "Boxer tomo la casa de Jones. Pulsa E para seguir.";
				return;
			}
			if (pildoraHallada && enAcceso()) pedirCine("n2_jones", "jones_piso2");
		}
	}

	void ordenarCapas(vector<Capa>& capas)
	{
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
	}

	void dibujarCelda(Graphics^ g, Bitmap^ img, int fila, int col, float x, float y, int lado)
	{
		if (img == nullptr || img->Width < 8 || img->Height < 8) return;
		int celda = img->Width / 8;
		if (fila < 0) fila = 0;
		if (col < 0) col = 0;
		if (fila > 7) fila = 7;
		if (col > 7) col = 7;
		System::Drawing::Rectangle origen(col * celda, fila * celda, celda, celda);
		g->DrawImage(img, System::Drawing::RectangleF(x - lado / 2.0f, y - lado / 2.0f, (float)lado, (float)lado), origen, GraphicsUnit::Pixel);
	}

	void dibujarProyectil(Graphics^ g, Proyectil* p)
	{
		GraphicsState^ estado = g->Save();
		float s = tallaEn((int)p->verY);
		if (p->esHerradura())
		{
			Bitmap^ img = cargarPng("herradura_giro_8x8.png");
			float levanta = (p->enPiso ? 64.0f : 248.0f) * s;
			int lado = (int)(232.0f * s);
			int col = p->enPiso ? 0 : (p->edad / 42) % 8;
			g->InterpolationMode = InterpolationMode::NearestNeighbor;
			dibujarCelda(g, img, p->filaGiro, col, p->verX, p->verY - levanta, lado);
			g->Restore(estado);
			return;
		}
		if (p->tipo == Proyectil::Tipo::Botella)
		{
			Bitmap^ img = cargarPng("niveles_2_3/sprites/acciones_64/efectos/botella_cerveza_giro_8x8_64.png");
			int cuadro = p->edad / 30 % 64;
			dibujarCelda(g, img, cuadro / 8, cuadro % 8, p->verX, p->verY - 164.0f * s, (int)(180.0f * s));
			g->Restore(estado);
			return;
		}
		float altura = 164.0f * s;
		g->TranslateTransform(p->verX, p->verY - altura);
		g->RotateTransform(atan2f(p->vy, p->vx) * 180.0f / 3.14159265f);
		g->FillEllipse(Brushes::Wheat, -12.0f * s, -3.0f * s, 24.0f * s, 6.0f * s);
		g->Restore(estado);
	}

	float tallaEn(int pieY)
	{
		Escena* e = buscarEscena(escenaId);
		int arriba = 1040;
		int abajo = 2840;
		if (e != NULL)
		{
			arriba = e->minY;
			abajo = e->maxY;
		}
		float tramo = (float)(abajo - arriba);
		if (tramo < 1) tramo = 1;
		float t = (pieY - arriba) / tramo;
		if (t < 0) t = 0;
		if (t > 1) t = 1;
		return 0.72f + 0.50f * t;
	}

	Bitmap^ celdaDe(const char* nombre, Bitmap^ hoja, int fila, int col, int filas, int columnas)
	{
		if (hoja == nullptr) return nullptr;
		if (filas < 1) filas = 1;
		if (columnas < 1) columnas = 1;
		if (fila < 0) fila = 0;
		if (col < 0) col = 0;
		if (fila >= filas) fila = filas - 1;
		if (col >= columnas) col = columnas - 1;
		string clave = string(nombre) + ":" + to_string(fila) + ":" + to_string(col);
		for (int i = 0; i < (int)celdas.size(); i++)
			if (celdas[i].clave == clave) return celdas[i].bmp;
		int cw = hoja->Width / columnas;
		int ch = hoja->Height / filas;
		if (cw < 1) cw = 1;
		if (ch < 1) ch = 1;
		Bitmap^ bmp = gcnew Bitmap(cw, ch, PixelFormat::Format32bppPArgb);
		Graphics^ recorte = Graphics::FromImage(bmp);
		recorte->CompositingMode = CompositingMode::SourceCopy;
		recorte->InterpolationMode = InterpolationMode::NearestNeighbor;
		recorte->DrawImage(hoja, System::Drawing::Rectangle(0, 0, cw, ch), System::Drawing::Rectangle(col * cw, fila * ch, cw, ch), GraphicsUnit::Pixel);
		delete recorte;
		CeldaGuardada guardada;
		guardada.clave = clave;
		guardada.bmp = bmp;
		celdas.push_back(guardada);
		return bmp;
	}

	void dibujarConTalla(Graphics^ g, Sprite* quien, const char* nombre, Bitmap^ img, float inclinacion = 0.0f)
	{
		System::Drawing::Rectangle cuerpo = quien->getCuerpoVisual();
		float pieX = cuerpo.X + cuerpo.Width / 2.0f;
		float pieY = quien->getPieVisualY();
		float s = tallaEn((int)pieY);
		Bitmap^ celda = celdaDe(nombre, img, quien->getIndiceY(), quien->getIndiceX(), quien->getFilas(), quien->getColumnas());
		if (inclinacion == 0.0f)
			quien->dibujarRecorte(g, celda, pieX, pieY, s);
		else
		{
			GraphicsState^ estado = g->Save();
			g->TranslateTransform(pieX, pieY);
			g->RotateTransform(inclinacion);
			quien->dibujarRecorte(g, celda, 0.0f, 0.0f, s);
			g->Restore(estado);
		}
		float dw = cuerpo.Width * s;
		float dh = cuerpo.Height * s;
		float anchoPata = dw * 0.28f;
		float altoPata = dh * 0.22f;
		System::Drawing::Rectangle patas((int)(pieX - anchoPata / 2.0f), (int)(pieY - altoPata), (int)anchoPata, (int)(altoPata + dh * 0.06f));
		cubrir(g, patas, (int)pieY);
	}

	void dibujarJonesArmado(Graphics^ g)
	{
		const char* nombre = "jones_escopeta_1x4.png";
		int fila = granjero->filaEscopeta();
		float x = (float)granjero->getPieX(), y = granjero->getPieVisualY();
		float s = 760.0f * tallaEn((int)y) / 256.0f;
		Bitmap^ celda = celdaDe(nombre, cargarPng(nombre), fila, 0, 4, 1);
		if (celda == nullptr) return;
		auto estado = g->Save();
		g->TranslateTransform(x, y);
		g->ScaleTransform(s, s);
		int retroceso = granjero->tiempoRetroceso();
		float inclinacion = 8.0f * retroceso / 260.0f;
		if (granjero->enGolpe()) inclinacion += 7.0f;
		g->RotateTransform(fila == 2 ? inclinacion : -inclinacion);
		g->DrawImage(celda, RectangleF(-160.0f, -235.0f, 320.0f, 256.0f));
		if (retroceso >= 155)
		{
			const float bocaX[] = {41, 73, -118, 125};
			const float bocaY[] = {-131, -184, -163, -164};
			float boca = bocaX[fila], alto = bocaY[fila];
			float destello = (retroceso - 155.0f) / 105.0f;
			float punta = fila == 2 ? -1.0f : 1.0f;
			auto llama = gcnew cli::array<PointF>{
				PointF(boca - 8, alto), PointF(boca, alto - 11),
				PointF(boca + 19 * punta, alto - 8), PointF(boca + (28 + 20 * destello) * punta, alto),
				PointF(boca + 14 * punta, alto + 7), PointF(boca, alto + 13)};
			SolidBrush^ fuego = gcnew SolidBrush(Color::FromArgb(100 + (int)(155 * destello), 255, 163, 64));
			g->FillPolygon(fuego, llama);
			g->FillEllipse(Brushes::LemonChiffon, boca - 7, alto - 5, 17.0f, 10.0f);
			delete fuego;
		}
		g->Restore(estado);
		cubrir(g, System::Drawing::Rectangle((int)x - 130, (int)y - 125, 260, 165), (int)y);
	}

	void dibujarPildoraJones(Graphics^ g)
	{
		float x = (float)pildoraJonesX, y = (float)pildoraJonesY;
		auto estado = g->Save();
		g->SmoothingMode = SmoothingMode::AntiAlias;
		SolidBrush^ sombra = gcnew SolidBrush(Color::FromArgb(142, 19, 10, 8));
		g->FillEllipse(sombra, x - 54, y - 9, 108.0f, 30.0f);
		delete sombra;
		g->TranslateTransform(x, y);
		g->RotateTransform(-23);
		g->FillEllipse(Brushes::SaddleBrown, -44.0f, -18.0f, 36.0f, 36.0f);
		g->FillEllipse(Brushes::Wheat, 7.0f, -18.0f, 36.0f, 36.0f);
		g->FillRectangle(Brushes::SaddleBrown, -26.0f, -18.0f, 27.0f, 36.0f);
		g->FillRectangle(Brushes::Wheat, 0.0f, -18.0f, 26.0f, 36.0f);
		g->DrawLine(Pens::LightGoldenrodYellow, 4.0f, -11.0f, 26.0f, -11.0f);
		g->Restore(estado);
	}

	void dibujarCombate(Graphics^ g)
	{
		if (boxer == NULL) return;
		if (pisoJones == 1 && !pildoraHallada && pildoraJonesX > 0) dibujarPildoraJones(g);
		vector<Capa> capas;
		Capa jugador;
		jugador.profundidad = (int)boxer->getPieVisualY();
		jugador.tipo = 1;
		jugador.indice = 0;
		capas.push_back(jugador);
		for (int i = 0; i < (int)humanos.size(); i++)
		{
			if (humanos[i]->getVidas() <= 0 && !humanos[i]->enGolpe()) continue;
			Capa c;
			c.profundidad = (int)humanos[i]->getPieVisualY();
			c.tipo = 2;
			c.indice = i;
			capas.push_back(c);
		}
		if (granjero != NULL && (granjero->estaVivo() || granjero->enGolpe()))
		{
			Capa c;
			c.profundidad = (int)granjero->getPieVisualY();
			c.tipo = 3;
			c.indice = 0;
			capas.push_back(c);
		}
		ordenarCapas(capas);
		for (int i = 0; i < (int)capas.size(); i++)
		{
			if (capas[i].tipo == 1)
			{
				if (derrota)
				{
					float x = (float)boxer->getPieX(), y = (float)boxer->getPieY();
					RebelionGranja::dibujarCaida(g, cargarPng("caida_boxer.png"), x, y, 880.0f * tallaEn((int)y), false);
					cubrir(g, System::Drawing::Rectangle((int)x - 135, (int)y - 60, 270, 84), (int)y);
					continue;
				}
				boxer->prepararCuadro(relojCombate);
				if (!boxer->parpadea(relojCombate))
				{
					const char* nombreHoja = "boxer_marcha_4x8_HD.png";
					if (boxer->getAtaque() == 1) nombreHoja = "boxer_lanzamiento_4x8_HD.png";
					else if (boxer->getAtaque() == 2) nombreHoja = "boxer_golpe_4x8_HD.png";
					dibujarConTalla(g, boxer, nombreHoja, cargarPng(nombreHoja));
				}
			}
			else if (capas[i].tipo == 2)
			{
				Humano* humano = humanos[capas[i].indice];
				humano->prepararCuadro();
				const char* hoja = "humano_botella_8x8.png";
				dibujarConTalla(g, humano, hoja, cargarPng(hoja), humano->inclinacionImpacto());
			}
			else
			{
				if (granjero->estaVivo())
					dibujarJonesArmado(g);
				else
				{
					granjero->prepararCuadro();
					dibujarConTalla(g, granjero, "granjero_jones_8x8.png", cargarPng("granjero_jones_8x8.png"));
				}
			}
		}
		for (int i = 0; i < (int)proyectiles.size(); i++)
			if (proyectiles[i]->activa) dibujarProyectil(g, proyectiles[i]);
		for (int i = 0; i < (int)efectos.size(); i++)
		{
			string archivo = efectos[i].tipo == 1 ? "destello.png" : "impacto.png";
			Bitmap^ img = cargarPng(archivo);
			if (img == nullptr) continue;
			g->DrawImage(img, System::Drawing::RectangleF(efectos[i].x - 24, efectos[i].y - 24, 48, 48));
		}
		if (debug)
		{
			g->DrawRectangle(Pens::Lime, boxer->getPieX() - 100, boxer->getPieY() - 36, 200, 72);
			if (pisoJones == 1 && enemigosVivos() == 0 && pildoraHallada)
				g->DrawRectangle(Pens::Yellow, accesoX, accesoY, accesoAncho, accesoAlto);
		}
	}

	void dibujarHudJones(Graphics^ g, int ancho, int alto)
	{
		if (!enJones || boxer == NULL) return;
		if (static_cast<Font^>(fuenteHudJones) == nullptr)
			fuenteHudJones = gcnew Font(L"Georgia", 16, FontStyle::Bold);
		Bitmap^ llena = cargarPng("vida_llena.png");
		Bitmap^ vacia = cargarPng("vida_vacia.png");
		SolidBrush^ caja = gcnew SolidBrush(Color::FromArgb(210, 24, 17, 15));
		SolidBrush^ crema = gcnew SolidBrush(Color::FromArgb(247, 224, 195));
		g->FillRectangle(caja, 24, 18, 260, 52);
		g->DrawString(L"Boxer", fuenteHudJones, crema, 36.0f, 30.0f);
		for (int i = 0; i < RebelionGranja::ParametrosJuego::Valor(RebelionGranja::AjusteJuego::VidasBoxer); i++)
		{
			Bitmap^ corazon = i < boxer->getVidas() ? llena : vacia;
			if (corazon != nullptr) g->DrawImage(corazon, System::Drawing::Rectangle(128 + i * 42, 26, 34, 34));
		}
		if (pisoJones == 2 && granjero != NULL)
		{
			g->FillRectangle(caja, ancho - 260, 18, 236, 52);
			g->DrawString(L"Jones", fuenteHudJones, crema, (float)(ancho - 246), 30.0f);
			int vj = granjero->getVidas();
			if (vj < 0) vj = 0;
			for (int i = 0; i < 3; i++)
			{
				Bitmap^ corazon = i < vj ? llena : vacia;
				if (corazon != nullptr) g->DrawImage(corazon, System::Drawing::Rectangle(ancho - 150 + i * 42, 26, 34, 34));
			}
		}
		int rivales = enemigosVivos();
		System::String^ linea;
		if (victoria) linea = L"Boxer tomó la casa de Jones. Pulsa E para seguir.";
		else if (puedeRecogerPildoraJones()) linea = L"E · Recoger la píldora del suelo";
		else if (pisoJones == 1 && !pildoraHallada && (rivales == 0 || enAcceso()))
			linea = L"Falta la píldora. Búscala en la taberna antes de subir.";
		else if (pisoJones == 1 && rivales == 0)
			linea = L"Píldora guardada. Sube por el paso de la derecha.";
		else
		{
			linea = pisoJones == 1 ? (pildoraHallada ? L"Taberna · Píldora 1/1" : L"Taberna · Busca la píldora") : L"Dormitorio";
			linea += L"   ·   Enemigos " + rivales.ToString() + L"   ·   Herraduras " + boxer->getHerraduras().ToString() + L"/"
				+ RebelionGranja::ParametrosJuego::Valor(RebelionGranja::AjusteJuego::Herraduras).ToString() + L"   ·   Espacio lanza";
		}
		g->FillRectangle(caja, 24, alto - 58, ancho - 48, 40);
		g->DrawString(linea, fuenteHudJones, crema, 36.0f, (float)(alto - 50));
		delete caja;
		delete crema;
	}

	bool enCasaJones() { return enJones; }
	bool getDerrota() { return derrota || causaCaida != CausaCaida::Ninguna; }
	CausaCaida getCausaCaida() { return causaCaida; }
	bool getVictoria() { return victoria; }

	void lanzar()
	{
		if (!enJones || boxer == NULL || derrota || victoria) return;
		if (boxer->getHerraduras() <= 0) return;
		boxer->empezarAtaque(1);
	}

	void golpear()
	{
		if (!enJones || boxer == NULL || derrota || victoria) return;
		boxer->empezarAtaque(2);
	}

	void entrarTrasCorte(const string& luego)
	{
		if (luego == "n3_sigilo_integrado") { guardarTramoSigilo(0); return; }
		if (luego == "jones_piso1")
		{
			empezarNivel2();
			return;
		}
		if (luego == "jones_piso2")
		{
			if (enJones && pisoJones == 1 && !pildoraHallada) return;
			int vidas = boxer != NULL ? boxer->getVidas() : 3;
			entrarPiso(2, vidas);
			enJones = boxer != NULL;
			fase = 2;
			return;
		}
		if (!luego.empty()) entrarMapa(luego);
	}

	void empezarNivel2()
	{
		if (buscarEscena("jones_piso1") == NULL)
		{
			aviso = "Falta el mapa de la taberna.";
			return;
		}
		cargarAcceso();
		entrarPiso(1, RebelionGranja::ParametrosJuego::Valor(RebelionGranja::AjusteJuego::VidasBoxer));
		if (boxer == NULL) return;
		enJones = true;
		fase = 2;
		editor = false;
		estadoPaso = Libre;
		terminado = false;
		finNivel = false;
	}

	void reiniciarNivel2()
	{
		if (!enJones) return;
		entrarPiso(1, RebelionGranja::ParametrosJuego::Valor(RebelionGranja::AjusteJuego::VidasBoxer), true);
		enJones = boxer != NULL;
	}

	void continuarTrasJones()
	{
		if (!enJones) return;
		enJones = false;
		derrota = false;
		victoria = false;
		borrarEnemigos();
		borrarProyectiles();
		if (boxer != NULL)
		{
			delete boxer;
			boxer = NULL;
		}
		altoMundo = 720;
		anchoMundo = 2880;
		fondoCocidoId = "";
		n2completo = true;
		jonesVencido = true;
		granjaPedida = true;
		fase = 2;
		pedirCine("n2_03", "n2_granja_animal");
	}
