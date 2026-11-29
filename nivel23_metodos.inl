	bool esMapaNuevo()
	{
		return escenaId == "n2_camino_alba" || escenaId == "n2_cabana_piso1" || escenaId == "n2_cabana_piso2"
			|| escenaId == "n2_granja_animal" || escenaId == "n3_pueblo_exilio" || escenaId == "n3_perimetro_sigilo"
			|| escenaId == "n3_arena_final" || escenaId == "final_granja";
	}

	int indiceCine(const string& id)
	{
		if (id == "n2_01") return 0;
		if (id == "n2_02") return 1;
		if (id == "n2_jones") return 2;
		if (id == "n2_03") return 3;
		if (id == "n3_00") return 4;
		if (id == "n3_01") return 5;
		if (id == "n3_recuerdo") return 6;
		if (id == "n3_reencuentro") return 7;
		if (id == "n3_boxer") return 8;
		if (id == "n3_duelo") return 9;
		if (id == "n3_voto") return 10;
		return -1;
	}

	string baseAssets()
	{
		string base = carpeta;
		size_t corte = base.rfind("datos");
		if (corte != string::npos) base = base.substr(0, corte);
		return base;
	}

	void cargarMapa(const string& png)
	{
		string ruta = unir(baseAssets(), "assets\\niveles_2_3\\mapas\\" + png);
		System::String^ archivo = gcnew System::String(ruta.c_str());
		if (!System::IO::File::Exists(archivo))
		{
			aviso = "Falta el mapa " + ruta;
			return;
		}
		Bitmap^ viejo = mapaDirecto;
		mapaDirecto = nullptr;
		if (viejo != nullptr) delete viejo;
		mapaDirecto = gcnew Bitmap(archivo);
		anchoMundo = mapaDirecto->Width;
		if (anchoMundo < 100) anchoMundo = 2172;
	}

	void limpiarCombate()
	{
		nAct = 0;
		for (int i = 0; i < 8; i++) { act[i].activo = false; act[i].anim.soltar(); }
		for (int i = 0; i < 6; i++) { tiro[i].vivo = false; tiro[i].anim.soltar(); }
		accionBoxer.soltar();
		balaViva = 0;
	}

	void sumarActor(int clase, int x, int y, int vida, int mira)
	{
		if (nAct >= 8) return;
		ActorN& a = act[nAct++];
		a.clase = clase;
		a.x = a.casaX = x;
		a.y = a.casaY = y;
		a.vida = a.vidaMax = vida;
		a.modo = 0;
		a.reloj = nAct * 11;
		a.mira = mira;
		a.invul = 0;
		a.marca = 0;
		a.activo = true;
		a.anim.soltar();
	}

	string duenoHoja(int clase)
	{
		if (clase == 0) return "humano_botella";
		if (clase == 1) return "humano_horca";
		if (clase == 2) return "humano_llaves";
		if (clase == 3) return "jones";
		if (clase == 4 || clase == 11) return "perro_guardian";
		if (clase == 5) return "escolta_rojo";
		if (clase == 6) return "escolta_azul";
		if (clase == 7) return "napoleon";
		if (clase == 8) return "boxer";
		if (clase == 9) return "rata";
		return "cuervo";
	}

	void ponerAnim(ActorN& a, const char* accion)
	{
		string id = duenoHoja(a.clase) + "/" + accion;
		if (a.clase == 7 && string(accion) == "caminar")
			id = faseJefe >= 2 ? "napoleon/caminar_armado" : "napoleon/caminar_n3";
		string archivo = "sprites/acciones_64/" + id + "_8x8_64.png";
		a.anim.empezar(cargarAccion(archivo), fichaAccion(id), a.mira < 0, false);
	}

	void empezarModo(int i, int modo)
	{
		ActorN& a = act[i];
		a.modo = modo;
		a.reloj = modo == 1 ? 28 : 0;
		const char* accion = "caminar";
		if (a.clase == 10) accion = modo == 2 ? "distraer" : "volar";
		else if (a.clase == 9) accion = "abrir_pestillo";
		else if (a.clase == 11) accion = "alerta";
		else if (modo == 0 || modo == 3) accion = (a.clase == 3 && modo == 3) ? "recargar" : (a.clase == 4 ? "perseguir" : "caminar");
		else if (modo == 1)
		{
			if (a.clase == 0) accion = "preparar_botella";
			else if (a.clase == 1) accion = "advertir";
			else if (a.clase == 2) accion = "proteger_llaves";
			else if (a.clase == 4) accion = "alerta";
			else if (a.clase == 7) accion = "acusar";
			else accion = "caminar";
		}
		else if (modo == 2)
		{
			if (a.clase == 0) accion = "lanzar_botella";
			else if (a.clase == 1) accion = "estocada";
			else if (a.clase == 2) accion = "entregar_llaves";
			else if (a.clase == 3 || a.clase == 5 || a.clase == 6) accion = "apuntar_disparar";
			else if (a.clase == 4) accion = "embestida";
			else if (a.clase == 7) accion = faseJefe >= 2 ? "disparar_escopeta" : "embestida";
			else if (a.clase == 8) accion = "derribar_escolta";
			else accion = "caminar";
		}
		else if (modo == 4) accion = (a.clase == 5 || a.clase == 6) ? "recibir_golpe" : (a.clase == 8 ? "recibir_disparo" : "recibir_golpe");
		else if (modo == 5 || modo == 6)
		{
			if (a.clase == 3) accion = "huir";
			else if (a.clase == 5 || a.clase == 6 || a.clase == 8) accion = a.clase == 8 ? "caida_final" : "caer";
			else if (a.clase == 7) accion = "derrota";
			else accion = "retirada";
		}
		if (a.clase == 4 && (modo == 5 || modo == 6)) accion = "retirada";
		ponerAnim(a, accion);
	}

	bool puntoSolido(int x, int y)
	{
		Escena* e = buscarEscena(escenaId);
		if (e == NULL) return false;
		if (x < e->minX || x > e->maxX || y < e->minY || y > e->maxY) return true;
		for (int i = 0; i < (int)e->piezas.size(); i++)
		{
			Pieza& p = e->piezas[i];
			if (x >= p.colX && x < p.colX + p.colAncho && y >= p.colY && y < p.colY + p.colAlto) return true;
		}
		return false;
	}

	bool veAlJugador(ActorN& a, int alcance, bool cono)
	{
		if (cerdo == NULL) return false;
		int dx = cerdo->getPieX() - a.x;
		int dy = cerdo->getPieY() - a.y;
		if (cono)
		{
			if (a.mira > 0 && dx < 0) return false;
			if (a.mira < 0 && dx > 0) return false;
		}
		if (dx < 0) dx = -dx;
		if (dy < 0) dy = -dy;
		if (dx > alcance || dy > 80) return false;
		int pasos = 6;
		for (int s = 1; s < pasos; s++)
		{
			int x = a.x + (cerdo->getPieX() - a.x) * s / pasos;
			int y = a.y + (cerdo->getPieY() - a.y) * s / pasos;
			if (puntoSolido(x, y)) return false;
		}
		return true;
	}

	int huecoTiro()
	{
		for (int i = 0; i < 6; i++) if (!tiro[i].vivo) return i;
		return -1;
	}

	void crearTiro(int tipo, int x, int y, int dx, int dy, int dueno, const char* hoja, bool bucle)
	{
		int i = huecoTiro();
		if (i < 0) return;
		tiro[i].tipo = tipo;
		tiro[i].x = x;
		tiro[i].y = y;
		tiro[i].dx = dx;
		tiro[i].dy = dy;
		tiro[i].dueno = dueno;
		tiro[i].vivo = true;
		string id = string("efectos/") + hoja;
		tiro[i].anim.empezar(cargarAccion(string("sprites/acciones_64/efectos/") + hoja + "_8x8_64.png"), fichaAccion(id), false, true);
	}

	void soltarProyectilJugador()
	{
		if (cerdo == NULL) return;
		bool izquierda = cerdo->getDirAtlas() == 2;
		crearTiro(1, cerdo->getPieX() + (izquierda ? -36 : 36), cerdo->getPieY() - 36, izquierda ? -16 : 16, 0, 0, "herradura_proyectil", true);
		fxPendiente = "fx_herradura.wav";
	}

	void danarJugador()
	{
		if (invulJugador > 0 || finNivel || esperaCine) return;
		vidaJugador--;
		invulJugador = 36;
		if (vidaJugador <= 0) vidaJugador = -1;
		else aviso = "Te alcanzo. Usa la cubierta.";
	}

	void danarActor(int i, int cuanto)
	{
		ActorN& a = act[i];
		if (!a.activo || a.invul > 0 || a.modo >= 5) return;
		if (a.clase == 10 || a.clase == 9 || a.clase == 11 || a.clase == 8) return;
		a.vida -= cuanto;
		a.invul = 18;
		if (a.vida <= 0)
		{
			a.vida = 0;
			if (a.clase == 2 && !tieneLlavero) empezarModo(i, 2);
			else empezarModo(i, 5);
			if (a.clase == 3) jonesVencido = true;
			if (a.clase == 7) vidaJefe = 0;
		}
		else empezarModo(i, 4);
	}

	void asegurarEscena(const char* id, int minX, int minY, int maxX, int maxY, int sx, int sy)
	{
		if (buscarEscena(id) != NULL) return;
		Escena n;
		n.id = id;
		n.nombre = id;
		n.fondo = id;
		n.minX = minX;
		n.minY = minY;
		n.maxX = maxX;
		n.maxY = maxY;
		n.spawnX = sx;
		n.spawnY = sy;
		escenas.push_back(n);
	}

	void obstaculosDe(const string& id)
	{
		Escena* e = buscarEscena(id);
		if (e == NULL || e->piezas.size() > 0) return;
		if (id == "n2_camino_alba")
		{
			ponerSolido(*e, "carro_grano", 765, 465, 210, 105);
			ponerSolido(*e, "sacos", 1090, 465, 125, 75);
			ponerSolido(*e, "rocas_bajas", 1335, 603, 210, 56);
		}
		else if (id == "n2_cabana_piso1")
		{
			ponerSolido(*e, "mesa", 320, 475, 310, 95);
			ponerSolido(*e, "cajas", 1310, 470, 225, 86);
			ponerSolido(*e, "barril", 1700, 476, 75, 82);
		}
		else if (id == "n2_cabana_piso2")
		{
			ponerSolido(*e, "aparador", 340, 405, 190, 89);
			ponerSolido(*e, "mesa_jones", 1510, 407, 170, 82);
		}
		else if (id == "n2_granja_animal")
		{
			ponerSolido(*e, "heno_izquierdo", 0, 490, 210, 100);
			ponerSolido(*e, "heno_derecho", 1990, 480, 182, 120);
		}
		else if (id == "n3_pueblo_exilio")
		{
			ponerSolido(*e, "fuente", 990, 435, 220, 80);
			ponerSolido(*e, "piedras", 1430, 605, 160, 55);
		}
		else if (id == "n3_perimetro_sigilo")
		{
			ponerSolido(*e, "pacas_izq", 355, 465, 178, 103);
			ponerSolido(*e, "carro", 775, 460, 237, 95);
			ponerSolido(*e, "barriles", 1110, 468, 128, 85);
			ponerSolido(*e, "seto", 1340, 460, 232, 95);
			ponerSolido(*e, "pacas_der", 1730, 462, 150, 98);
		}
		else if (id == "n3_arena_final" || id == "final_granja")
		{
			ponerSolido(*e, "carreta_izq", 85, 435, 220, 84);
			ponerSolido(*e, "caja_izq", 490, 450, 150, 75);
			ponerSolido(*e, "pacas_der", 1840, 425, 245, 92);
		}
	}

	void entrarMapa(const string& id)
	{
		limpiarCombate();
		fase = 2;
		finNivel = false;
		esperaCine = false;
		if (id == "n2_camino_alba")
		{
			asegurarEscena(id.c_str(), 50, 454, 2120, 655, 175, 545);
			cargarMapa("n2_camino_alba.png");
			protagonistaBola = false;
			vidaJugador = 5;
			sumarActor(10, 1500, 430, 1, 1);
			sumarActor(9, 1780, 590, 1, -1);
			aviso = "Jones cargo el grano y se refugio en la cabana. Recupera las llaves y el alimento.";
		}
		else if (id == "n2_cabana_piso1")
		{
			asegurarEscena(id.c_str(), 95, 475, 2080, 673, 165, 600);
			cargarMapa("n2_cabana_piso1.png");
			protagonistaBola = false;
			vidaJugador = 5;
			sumarActor(0, 700, 620, 2, 1);
			sumarActor(1, 1500, 620, 2, -1);
			if (!tieneLlavero) sumarActor(2, 1220, 610, 2, -1);
			aviso = "Recupera las llaves y abre el almacen. Usa la mesa y las cajas como cubierta.";
		}
		else if (id == "n2_cabana_piso2")
		{
			asegurarEscena(id.c_str(), 65, 402, 2100, 591, 210, 535);
			cargarMapa("n2_cabana_piso2.png");
			protagonistaBola = false;
			vidaJugador = 5;
			if (!jonesVencido) sumarActor(3, 1760, 520, 4, -1);
			aviso = "Jones apunta, dispara una vez y necesita recargar. Cubrete y contraataca.";
		}
		else if (id == "n2_granja_animal")
		{
			asegurarEscena(id.c_str(), 90, 460, 2110, 660, 340, 550);
			cargarMapa("n2_granja_animal.png");
			protagonistaBola = false;
			sumarActor(7, 1180, 560, 9, -1);
			sumarActor(11, 980, 590, 1, 1);
			sumarActor(11, 1060, 600, 1, -1);
			n2completo = true;
			aviso = "Bola de Nieve escribe lo que acordo la asamblea. Nadie volvera a ser vendido.";
		}
		else if (id == "n3_pueblo_exilio")
		{
			asegurarEscena(id.c_str(), 65, 446, 2100, 664, 170, 550);
			cargarMapa("n3_pueblo_exilio.png");
			protagonistaBola = true;
			vidaJugador = 3;
			aviso = "Recupera el plano del molino y el libro del grano. Sin las dos pruebas no hay regreso.";
		}
		else if (id == "n3_perimetro_sigilo")
		{
			asegurarEscena(id.c_str(), 70, 440, 2100, 667, 165, 565);
			cargarMapa("n3_perimetro_sigilo.png");
			protagonistaBola = true;
			vidaJugador = 3;
			sumarActor(4, 520, 560, 2, 1);
			sumarActor(4, 1080, 600, 2, -1);
			sumarActor(4, 1560, 560, 2, 1);
			sumarActor(8, 1960, 575, 9, -1);
			aviso = "Los perros ven hacia donde miran. El carro, el seto y las pacas rompen su vista.";
		}
		else if (id == "n3_arena_final")
		{
			asegurarEscena(id.c_str(), 65, 415, 2100, 670, 225, 560);
			cargarMapa("n3_arena_final.png");
			protagonistaBola = true;
			if (vidaJugador < 1) vidaJugador = 3;
			if (faseJefe < 1) faseJefe = 1;
			if (vidaJefe < 1) vidaJefe = 5;
			sumarActor(7, 1680, 545, vidaJefe, -1);
			act[nAct - 1].vida = vidaJefe;
			sumarActor(5, 520, 480, faseJefe >= 3 || vioMuerteBoxer ? 0 : 2, 1);
			sumarActor(6, 520, 640, faseJefe >= 3 || vioMuerteBoxer ? 0 : 2, 1);
			sumarActor(8, 900, 600, 9, 1);
			if (faseJefe >= 2 || vioMuerteBoxer) empezarModo(nAct - 1, vioMuerteBoxer ? 6 : 2);
			if (vioMuerteBoxer)
			{
				for (int i = 0; i < nAct; i++)
					if (act[i].clase == 5 || act[i].clase == 6) empezarModo(i, 6);
			}
			aviso = faseJefe >= 3 ? "Rompe su defensa. La cinematica no gana la pelea por ti." : "Esquiva los disparos. Golpea a Napoleon cuando termine su embestida.";
		}
		else
		{
			aviso = "Escena desconocida: " + id;
			return;
		}
		escenaId = id;
		obstaculosDe(id);
		Escena* e = buscarEscena(id);
		ckX = e != NULL ? e->spawnX : 200;
		ckY = e != NULL ? e->spawnY : 540;
		refugioX = ckX;
		refugioY = ckY;
		if (cerdo != NULL) cerdo->ponerPies(ckX, ckY);
		fondoCocidoId = "";
		cortarCamara = true;
		for (int i = 0; i < nAct; i++) empezarModo(i, act[i].modo);
		guardarV2();
	}

	void saltarHastaSiguienteCine()
	{
		if (esperaCine || !cortePedido.empty() || (finNivel && eleccionFinal != 0)) return;
		if (!esMapaNuevo())
		{
			if (fase <= 0)
			{
				terminado = true;
				aviso = "P salta al discurso del Mayor.";
				return;
			}
			for (int i = 0; i < 4; i++) grupoOk[i] = true;
			planYa = true;
			esperandoTexto = false;
			pedirPlan = true;
			aviso = "P salta a la discusion del plan.";
			return;
		}
		if (escenaId == "n2_camino_alba")
		{
			vioHuellas = true;
			vioSacos = true;
			cineVisto[1] = false;
			pedirCine("n2_02", "n2_cabana_piso1");
			aviso = "P salta a la planta baja.";
			return;
		}
		if (escenaId == "n2_cabana_piso1")
		{
			tieneLlavero = true;
			llaveroEntregado = true;
			almacenAbierto = true;
			cineVisto[2] = false;
			pedirCine("n2_jones", "n2_cabana_piso2");
			aviso = "P salta al piso de Jones.";
			return;
		}
		if (escenaId == "n2_cabana_piso2")
		{
			jonesVencido = true;
			granjaPedida = true;
			cineVisto[3] = false;
			pedirCine("n2_03", "n2_granja_animal");
			aviso = "P salta a la fundacion.";
			return;
		}
		if (escenaId == "n2_granja_animal")
		{
			panelRegla = 10;
			cineVisto[4] = false;
			pedirCine("n3_00", "");
			aviso = "P salta al molino y al exilio.";
			return;
		}
		if (escenaId == "n3_pueblo_exilio")
		{
			pruebaPlano = true;
			pruebaLibro = true;
			cineVisto[6] = false;
			pedirCine("n3_recuerdo", "n3_perimetro_sigilo");
			aviso = "P salta al recuerdo y al sigilo.";
			return;
		}
		if (escenaId == "n3_perimetro_sigilo")
		{
			cineVisto[7] = false;
			pedirCine("n3_reencuentro", "n3_arena_final");
			aviso = "P salta al reencuentro y a la arena.";
			return;
		}
		if (escenaId == "n3_arena_final")
		{
			if (!cineVisto[8])
			{
				faseJefe = 2;
				vidaJefe = 2;
				pedirCine("n3_boxer", "");
				aviso = "P salta a la caida de Boxer.";
				return;
			}
			if (!cineVisto[9])
			{
				vioMuerteBoxer = true;
				herraduraSuelo = false;
				tieneCarga = true;
				dueloPedido = true;
				pedirCine("n3_duelo", "");
				aviso = "P salta al duelo.";
				return;
			}
			vidaJefe = 0;
			faseJefe = 3;
			votoPedido = true;
			cineVisto[10] = false;
			for (int i = 0; i < nAct; i++) if (act[i].clase == 7) act[i].vida = 0;
			pedirCine("n3_voto", "");
			aviso = "P salta al voto.";
		}
	}

	void pedirCine(const char* id, const char* luego)
	{
		int k = indiceCine(id);
		if (k >= 0 && cineVisto[k])
		{
			if (luego != NULL && luego[0] != 0) entrarMapa(luego);
			return;
		}
		if (!cortePedido.empty()) return;
		cortePedido = id;
		escenaTrasCorte = luego == NULL ? "" : luego;
		esperaCine = true;
	}

	void pensarActor(int i)
	{
		ActorN& a = act[i];
		if (!a.activo) return;
		if (a.invul > 0) a.invul--;
		if (a.clase == 10)
		{
			a.y = a.casaY + (a.reloj % 40 < 20 ? -8 : 8);
			a.reloj++;
			return;
		}
		if (a.clase == 9)
		{
			if (a.modo == 0 && cerdo != NULL && cerdo->getPieX() > 1650)
				empezarModo(i, 2);
			if (a.modo == 2 && a.anim.terminadaYa()) a.modo = 6;
			return;
		}
		if (a.clase == 11) return;
		if (a.modo == 6) return;
		if (a.modo == 5)
		{
			if (a.anim.terminadaYa()) a.modo = 6;
			return;
		}
		if (a.modo == 4)
		{
			if (!a.anim.terminadaYa()) return;
			if (a.vida <= 0) empezarModo(i, 5);
			else empezarModo(i, 0);
			return;
		}
		if (a.modo == 2)
		{
			if (a.clase == 7 && faseJefe < 2)
				a.x += (cerdo->getPieX() > a.x ? 3 : -3);
			if (a.clase == 8 && !vioMuerteBoxer)
			{
				int meta = 520;
				a.x += a.x < meta ? 3 : -3;
				for (int k = 0; k < nAct; k++)
					if ((act[k].clase == 5 || act[k].clase == 6) && act[k].vida > 0 && (act[k].x - a.x) * (act[k].x - a.x) < 70 * 70)
						danarActor(k, 9);
			}
			if (a.clase == 1 && a.anim.cuadroActual() > 30 && a.anim.cuadroActual() < 42 && veAlJugador(a, 70, false))
				danarJugador();
			if (a.anim.terminadaYa())
			{
				if (a.clase == 2 && tieneLlavero) empezarModo(i, 5);
				else { a.modo = 3; a.reloj = 36; }
			}
			return;
		}
		if (a.modo == 3)
		{
			if (a.clase == 3 && !a.anim.terminadaYa()) return;
			a.reloj--;
			if (a.reloj <= 0) empezarModo(i, 0);
			return;
		}
		if (a.modo == 1)
		{
			a.reloj--;
			if (a.reloj <= 0) empezarModo(i, 2);
			return;
		}
		a.reloj++;
		if (escenaId == "n3_perimetro_sigilo" && a.clase == 4)
		{
			if (veAlJugador(a, 260, true))
			{
				a.marca++;
				if (a.marca > 12)
				{
					aviso = "Escapa de su vista y vuelve al ultimo refugio.";
					if (cerdo != NULL) cerdo->ponerPies(refugioX, refugioY);
					a.marca = 0;
				}
				return;
			}
			a.marca = 0;
		}
		bool pacifico = escenaId == "n2_camino_alba" || escenaId == "n2_granja_animal" || escenaId == "n3_pueblo_exilio" || escenaId == "n3_perimetro_sigilo";
		if (a.reloj > 80) { a.reloj = 0; a.mira = -a.mira; if (a.clase != 8) empezarModo(i, 0); }
		int nx = a.x + a.mira * 2;
		if (!puntoSolido(nx, a.y) && a.clase != 8 && a.clase != 7 && a.clase != 3 && a.clase != 5 && a.clase != 6) a.x = nx;
		if (!pacifico && a.clase != 8 && veAlJugador(a, 190, false)) empezarModo(i, 1);
		if (!pacifico && a.clase == 3 && a.reloj > 40) empezarModo(i, 2);
		if (!pacifico && (a.clase == 5 || a.clase == 6) && a.vida > 0 && a.reloj > 50) empezarModo(i, 2);
		if (!pacifico && a.clase == 7 && a.vida > 0 && a.reloj > 55) empezarModo(i, 2);
	}

	void moverTiros()
	{
		for (int i = 0; i < 6; i++)
		{
			if (!tiro[i].vivo) continue;
			if (tiro[i].tipo == 3)
			{
				if (tiro[i].anim.terminadaYa()) tiro[i].vivo = false;
				continue;
			}
			tiro[i].x += tiro[i].dx;
			tiro[i].y += tiro[i].dy;
			if (tiro[i].tipo == 2) tiro[i].dy += 1;
			bool muro = puntoSolido(tiro[i].x, tiro[i].y) || tiro[i].x < 10 || tiro[i].x > anchoMundo - 10 || tiro[i].y > 700;
			if (muro)
			{
				if (tiro[i].tipo == 2)
				{
					tiro[i].tipo = 3;
					tiro[i].dx = tiro[i].dy = 0;
					tiro[i].anim.empezar(cargarAccion("sprites/acciones_64/efectos/botella_rotura_8x8_64.png"), fichaAccion("efectos/botella_rotura"), false, true);
				}
				else tiro[i].vivo = false;
				continue;
			}
			if (tiro[i].dueno == 1 && cerdo != NULL)
			{
				int dx = cerdo->getPieX() - tiro[i].x;
				int dy = cerdo->getPieY() - tiro[i].y;
				if (dx * dx + dy * dy < 36 * 36) { danarJugador(); tiro[i].vivo = false; }
			}
			if (tiro[i].dueno == 0)
			{
				for (int k = 0; k < nAct; k++)
				{
					if (!act[k].activo || act[k].vida <= 0) continue;
					int dx = act[k].x - tiro[i].x;
					int dy = act[k].y - tiro[i].y;
					if (dx * dx + dy * dy < 42 * 42) { danarActor(k, guardiaRota && act[k].clase == 7 ? 2 : 1); tiro[i].vivo = false; break; }
				}
			}
		}
	}

	void pasoNivel23()
	{
		if (esperaCine || !cortePedido.empty() || finNivel) return;
		if (vidaJugador < 0)
		{
			int jefe = vidaJefe;
			int fj = faseJefe;
			string escena = escenaId;
			aviso = "Caiste. Vuelves al ultimo refugio de esta escena.";
			entrarMapa(escena);
			vidaJefe = jefe;
			faseJefe = fj;
			vidaJugador = protagonistaBola ? 3 : 5;
			if (cerdo != NULL) cerdo->ponerPies(ckX, ckY);
			return;
		}
		if (pulsoE > 0) pulsoE--;
		if (invulJugador > 0) invulJugador--;
		if (cerdo != NULL && escenaId == "n3_perimetro_sigilo")
		{
			bool visto = false;
			for (int i = 0; i < nAct; i++)
				if (act[i].activo && act[i].clase == 4 && veAlJugador(act[i], 260, true)) visto = true;
			if (!visto)
			{
				Escena* e = buscarEscena(escenaId);
				bool cerca = false;
				if (e != NULL)
				{
					for (int i = 0; i < (int)e->piezas.size(); i++)
					{
						Pieza& p = e->piezas[i];
						int cx = p.colX + p.colAncho / 2;
						int dx = cerdo->getPieX() - cx;
						if (dx < 0) dx = -dx;
						int dy = cerdo->getPieY() - (p.colY + p.colAlto);
						if (dy < 0) dy = -dy;
						if (dx < p.colAncho / 2 + 36 && dy < 48) cerca = true;
					}
				}
				if (cerca)
				{
					refugioX = cerdo->getPieX();
					refugioY = cerdo->getPieY();
				}
			}
		}
		for (int i = 0; i < nAct; i++) pensarActor(i);
		moverTiros();
		if (accionBoxer.enCurso() && golpeEmbestida == 0 && accionBoxer.cuadroActual() >= 28 && accionBoxer.cuadroActual() <= 44)
		{
			for (int i = 0; i < nAct; i++)
			{
				if (!act[i].activo || act[i].vida <= 0) continue;
				int dx = act[i].x - cerdo->getPieX();
				int dy = act[i].y - cerdo->getPieY();
				if (dx * dx + dy * dy < 80 * 80)
				{
					danarActor(i, guardiaRota && act[i].clase == 7 ? 2 : 1);
					golpeEmbestida = 1;
				}
			}
		}
		if (!accionBoxer.enCurso()) golpeEmbestida = 0;
		if (escenaId == "n2_camino_alba" && cineVisto[0] && vioHuellas && !ambienteBoxer && !RebelionGranja::Sonido::vozActiva())
		{
			ambienteBoxer = true;
			RebelionGranja::Sonido::vozRuta(gcnew System::String(unir(baseAssets(), "assets\\niveles_2_3\\audio\\voces_elevenlabs\\n2_camino_ambiente_boxer.mp3").c_str()));
		}
		if (escenaId == "n2_camino_alba" && !ambienteNapoleon && cerdo != NULL && cerdo->getPieX() > 1550 && !RebelionGranja::Sonido::vozActiva())
		{
			ambienteNapoleon = true;
			RebelionGranja::Sonido::vozRuta(gcnew System::String(unir(baseAssets(), "assets\\niveles_2_3\\audio\\voces_elevenlabs\\n2_camino_ambiente_napoleon.mp3").c_str()));
		}
		if (escenaId == "n2_cabana_piso2" && jonesVencido && !granjaPedida)
		{
			bool quieto = true;
			for (int i = 0; i < nAct; i++) if (act[i].clase == 3 && act[i].modo < 6) quieto = false;
			if (quieto) { granjaPedida = true; pedirCine("n2_03", "n2_granja_animal"); }
		}
		if (escenaId == "n3_arena_final" && !finNivel)
		{
			for (int i = 0; i < nAct; i++) if (act[i].clase == 7) vidaJefe = act[i].vida;
			if (faseJefe == 1 && vidaJefe <= 3)
			{
				faseJefe = 2;
				aviso = "Napoleon toma la escopeta escondida. Boxer aparta a los escoltas.";
				for (int i = 0; i < nAct; i++)
				{
					if (act[i].clase == 7) empezarModo(i, 2);
					if (act[i].clase == 8) empezarModo(i, 2);
				}
			}
			bool escoltasFuera = true;
			for (int i = 0; i < nAct; i++)
				if ((act[i].clase == 5 || act[i].clase == 6) && act[i].vida > 0) escoltasFuera = false;
			if (faseJefe == 2 && escoltasFuera && vidaJefe <= 2 && !vioMuerteBoxer)
				pedirCine("n3_boxer", "");
			if (faseJefe >= 3 && vidaJefe <= 0 && !votoPedido)
			{
				votoPedido = true;
				pedirCine("n3_voto", "");
			}
		}
		for (int i = 0; i < nAct; i++)
		{
			if (!act[i].activo) continue;
			if (act[i].anim.tomarEntrega() && !tieneLlavero)
			{
				tieneLlavero = true;
				llaveroEntregado = true;
				aviso = "El custodio entrega el llavero. No vuelve a entregarlo.";
				fxPendiente = "fx_llave.wav";
			}
			if (act[i].anim.tomarProyectil())
			{
				int dir = act[i].mira < 0 ? -1 : 1;
				if (act[i].clase == 0) crearTiro(2, act[i].x + dir * 20, act[i].y - 40, dir * 8, -8, 1, "botella_vuelo", true);
				else crearTiro(4, act[i].x + dir * 24, act[i].y - 36, dir * 18, 0, 1, "perdigones", true);
				fxPendiente = act[i].clase == 0 ? "fx_madera.wav" : "fx_disparo.wav";
			}
		}
	}

	void avanzarNivel23(int milis)
	{
		if (!esMapaNuevo()) return;
		for (int i = 0; i < nAct; i++) if (act[i].activo) act[i].anim.avanzar(milis);
		for (int i = 0; i < 6; i++) if (tiro[i].vivo) tiro[i].anim.avanzar(milis);
	}

	void atacarPrincipal()
	{
		if (esperaCine || finNivel || accionBoxer.enCurso() || cerdo == NULL) return;
		if (protagonistaBola)
		{
			accionBoxer.empezar(cargarAccion("sprites/acciones_64/bola_de_nieve/embestida_8x8_64.png"), fichaAccion("bola_de_nieve/embestida"), cerdo->getDirAtlas() == 2, false);
			return;
		}
		if (herraduras <= 0) { aviso = "No quedan herraduras."; return; }
		if (huecoTiro() < 0) return;
		herraduras--;
		bool izquierda = cerdo->getDirAtlas() == 2;
		accionBoxer.empezar(cargarAccion("sprites/acciones_64/boxer/lanzar_herradura_8x8_64.png"), fichaAccion("boxer/lanzar_herradura"), izquierda, false);
	}

	void usarEmbestida()
	{
		if (!esMapaNuevo() || esperaCine || finNivel || accionBoxer.enCurso() || cerdo == NULL) return;
		bool izquierda = cerdo->getDirAtlas() == 2;
		if (protagonistaBola && tieneCarga && !cargaUsada)
		{
			cargaUsada = true;
			guardiaRota = true;
			accionBoxer.empezar(cargarAccion("sprites/acciones_64/bola_de_nieve/carga_herradura_8x8_64.png"), fichaAccion("bola_de_nieve/carga_herradura"), izquierda, false);
			vidaJefe -= 2;
			if (vidaJefe < 0) vidaJefe = 0;
			for (int i = 0; i < nAct; i++) if (act[i].clase == 7) act[i].vida = vidaJefe;
			aviso = "La herradura de Boxer rompe la guardia de Napoleon. Solo esta carga.";
			return;
		}
		if (protagonistaBola) return;
		accionBoxer.empezar(cargarAccion("sprites/acciones_64/boxer/embestida_8x8_64.png"), fichaAccion("boxer/embestida"), izquierda, false);
	}

	void interactuarNivel23()
	{
		if (pulsoE > 0 || esperaCine || finNivel || cerdo == NULL) return;
		pulsoE = 12;
		if (escenaId == "n2_camino_alba")
		{
			if (pieEn(535, 495, 115, 95)) { vioHuellas = true; aviso = "Las ruedas van hacia la cabana. Entre las marcas hay granos derramados."; guardarV2(); return; }
			if (pieEn(1110, 510, 105, 68)) { vioSacos = true; aviso = "En la lista aparecen crias y animales de trabajo. Sus nombres estan tachados como mercancia."; guardarV2(); return; }
			if (pieEn(1910, 478, 220, 130))
			{
				if (!vioHuellas || !vioSacos) aviso = "Antes de la puerta, mira las huellas y el registro de los sacos.";
				else { aviso = "Las aves distraen por la ventana. Las ratas buscan el pestillo. Boxer entra por la puerta."; pedirCine("n2_02", "n2_cabana_piso1"); }
				return;
			}
		}
		else if (escenaId == "n2_cabana_piso1")
		{
			if (pieEn(1150, 495, 115, 105))
			{
				if (!tieneLlavero) aviso = "El almacen sigue cerrado. El tercer hombre custodia el llavero.";
				else if (!almacenAbierto) { almacenAbierto = true; aviso = "Dentro esperan los animales encerrados y el alimento retenido. Ya pueden salir."; fxPendiente = "fx_porton.wav"; guardarV2(); }
				else aviso = "El almacen ya esta abierto.";
				return;
			}
			if (pieEn(1870, 485, 230, 150))
			{
				if (!almacenAbierto || !tieneLlavero) aviso = "Primero libera el almacen. Jones conserva la orden de venta arriba.";
				else pedirCine("n2_jones", "n2_cabana_piso2");
				return;
			}
		}
		else if (escenaId == "n2_granja_animal")
		{
			if (pieEn(1030, 460, 550, 175))
			{
				panelRegla++;
				if (panelRegla > 10) panelRegla = 10;
				if (panelRegla == 1) aviso = "1. Todos tienen voz y voto. 2. Nadie sera vendido.";
				else if (panelRegla == 2) aviso = "3. El alimento es de todos. 4. Ningun animal usara armas contra otro.";
				else if (panelRegla == 3) aviso = "5. La casa de Jones queda cerrada salvo acuerdo. 6. Nadie gobierna por miedo.";
				else if (panelRegla == 4) aviso = "7. Los perros protegen a todos. 8. Nadie oculta grano ni documentos.";
				else aviso = "9. Las reglas cambian con el voto de todos. 10. Nadie vale mas por su fuerza. Napoleon se lleva a los cachorros. La escopeta queda sellada.";
				return;
			}
			if (pieEn(1870, 500, 200, 140))
			{
				if (panelRegla < 4) aviso = "Lee el muro antes de seguir.";
				else pedirCine("n3_00", "");
				return;
			}
		}
		else if (escenaId == "n3_pueblo_exilio")
		{
			if (!pruebaPlano && pieEn(620, 520, 140, 120)) { pruebaPlano = true; aviso = "La primera hoja lleva la letra y las correcciones de Bola de Nieve."; guardarV2(); return; }
			if (!pruebaLibro && pieEn(1280, 520, 140, 120)) { pruebaLibro = true; aviso = "La reserva comun fue desviada a la cabana. Firma: Napoleon."; guardarV2(); return; }
			if (pieEn(1900, 460, 210, 140))
			{
				if (!pruebaPlano || !pruebaLibro) aviso = string(!pruebaPlano ? "Falta el plano original." : "Falta el libro del grano.");
				else pedirCine("n3_recuerdo", "n3_perimetro_sigilo");
				return;
			}
		}
		else if (escenaId == "n3_perimetro_sigilo")
		{
			if (pieEn(1900, 500, 200, 150))
			{
				if (!pruebaPlano || !pruebaLibro) aviso = "Sin las dos pruebas, Boxer no puede creerte.";
				else pedirCine("n3_reencuentro", "n3_arena_final");
				return;
			}
		}
		else if (escenaId == "n3_arena_final" && herraduraSuelo && pieEn(1000, 500, 180, 140))
		{
			herraduraSuelo = false;
			tieneCarga = true;
			aviso = "La fuerza de Boxer abrio esta granja. Una unica carga puede romper la guardia.";
			if (!dueloPedido) { dueloPedido = true; pedirCine("n3_duelo", ""); }
			guardarV2();
		}
	}

	void dibujarNivel23(Graphics^ g)
	{
		for (int i = 0; i < nAct; i++)
		{
			if (!act[i].activo) continue;
			int w = 78, h = 96;
			if (act[i].clase == 8) { w = 120; h = 112; }
			else if (act[i].clase == 4) { w = 90; h = 70; }
			else if (act[i].clase == 11) { w = 44; h = 34; }
			else if (act[i].clase == 10) { w = 74; h = 52; }
			else if (act[i].clase == 9) { w = 46; h = 32; }
			else if (act[i].clase == 7) { w = 72; h = 80; }
			act[i].anim.dibujar(g, act[i].x, act[i].y, w, h);
			if (debug && act[i].clase == 4 && escenaId == "n3_perimetro_sigilo")
			{
				Pen^ amarillo = gcnew Pen(Color::FromArgb(160, 220, 180, 40), 2);
				int x2 = act[i].x + act[i].mira * 260;
				g->DrawLine(amarillo, act[i].x, act[i].y, x2, act[i].y);
				delete amarillo;
			}
		}
		for (int i = 0; i < 6; i++)
			if (tiro[i].vivo) tiro[i].anim.dibujar(g, tiro[i].x, tiro[i].y, 64, 64);
		if (herraduraSuelo)
		{
			SolidBrush^ metal = gcnew SolidBrush(Color::FromArgb(230, 190, 190));
			g->FillEllipse(metal, 1088, 530, 28, 16);
			delete metal;
		}
		if (escenaId == "n3_pueblo_exilio")
		{
			Pen^ oro = gcnew Pen(Color::FromArgb(220, 214, 168, 72), 2);
			if (!pruebaPlano) g->DrawEllipse(oro, 660, 540, 36, 36);
			if (!pruebaLibro) g->DrawEllipse(oro, 1320, 540, 36, 36);
			delete oro;
		}
	}

	string consumirCorte()
	{
		string s = cortePedido;
		cortePedido = "";
		return s;
	}

	void confirmarCorte(const string& id)
	{
		int k = indiceCine(id);
		if (k >= 0) cineVisto[k] = true;
		esperaCine = false;
		string luego = escenaTrasCorte;
		escenaTrasCorte = "";
		if (id == "n3_00") { pedirCine("n3_01", "n3_pueblo_exilio"); return; }
		if (id == "n3_boxer")
		{
			vioMuerteBoxer = true;
			herraduraSuelo = true;
			for (int i = 0; i < nAct; i++) if (act[i].clase == 8) empezarModo(i, 6);
			aviso = "Una herradura queda en el suelo. Recogela cuando la arena vuelva a estar activa.";
			guardarV2();
			return;
		}
		if (id == "n3_duelo")
		{
			faseJefe = 3;
			aviso = "Rompe su defensa y decide la pelea jugando.";
			guardarV2();
			return;
		}
		if (id == "n3_voto")
		{
			n2completo = true;
			n3completo = true;
			finNivel = true;
			escenaId = "final_granja";
			eleccionFinal = 0;
			aviso = "La granja ha quedado en silencio. Falta Boxer, pero nadie vuelve a estar encerrado.";
			guardarV2();
			return;
		}
		if (!luego.empty()) entrarMapa(luego);
		else guardarV2();
	}

	void guardarV2()
	{
		if (!esMapaNuevo() && escenaId != "final_granja") return;
		string tmp = unir(carpeta, "progreso.tmp");
		string fin = unir(carpeta, "progreso.txt");
		ofstream out(tmp.c_str());
		if (!out) return;
		out << "V2 " << escenaId << " " << (protagonistaBola ? 1 : 0) << " " << ckX << " " << ckY << " "
			<< vidaJugador << " " << herraduras << " " << vidaJefe << " " << faseJefe << " "
			<< (vioHuellas ? 1 : 0) << " " << (vioSacos ? 1 : 0) << " " << (tieneLlavero ? 1 : 0) << " "
			<< (almacenAbierto ? 1 : 0) << " " << (jonesVencido ? 1 : 0) << " " << (pruebaPlano ? 1 : 0) << " "
			<< (pruebaLibro ? 1 : 0) << " " << (vioMuerteBoxer ? 1 : 0) << " " << (herraduraSuelo ? 1 : 0) << " "
			<< (tieneCarga ? 1 : 0) << " " << (cargaUsada ? 1 : 0) << " " << (guardiaRota ? 1 : 0) << " "
			<< (n2completo ? 1 : 0) << " " << (n3completo ? 1 : 0) << " " << eleccionFinal << " "
			<< (ambienteBoxer ? 1 : 0) << " " << (ambienteNapoleon ? 1 : 0) << " " << panelRegla;
		for (int i = 0; i < 12; i++) out << " " << (cineVisto[i] ? 1 : 0);
		out << "\n";
		out.close();
		remove(fin.c_str());
		rename(tmp.c_str(), fin.c_str());
	}

	void cargarV2(ifstream& in)
	{
		string escena;
		int bola = 0, vida = 5, her = 6, jefe = 5, fj = 1, elec = 0;
		int f1, f2, f3, f4, f5, f6, f7, f8, f9, f10, f11, f12, f13, f14, f15, f16, f17, regla;
		in >> escena >> bola >> ckX >> ckY >> vida >> her >> jefe >> fj;
		in >> f1 >> f2 >> f3 >> f4 >> f5 >> f6 >> f7 >> f8 >> f9 >> f10 >> f11 >> f12 >> f13 >> f14 >> elec >> f15 >> f16 >> regla;
		for (int i = 0; i < 12; i++) { int v = 0; in >> v; cineVisto[i] = v != 0; }
		vioHuellas = f1; vioSacos = f2; tieneLlavero = f3; llaveroEntregado = f3; almacenAbierto = f4;
		jonesVencido = f5; granjaPedida = f5; pruebaPlano = f6; pruebaLibro = f7; vioMuerteBoxer = f8;
		herraduraSuelo = f9; tieneCarga = f10; cargaUsada = f11; guardiaRota = f12; n2completo = f13; n3completo = f14;
		ambienteBoxer = f15; ambienteNapoleon = f16; panelRegla = regla; eleccionFinal = elec;
		faseJefe = fj; vidaJefe = jefe; herraduras = her;
		int px = ckX;
		int py = ckY;
		int vidaSalva = vida;
		int jefeSalva = jefe;
		int faseSalva = fj;
		if (escena == "final_granja")
		{
			entrarMapa("n3_arena_final");
			escenaId = "final_granja";
			finNivel = true;
			ckX = px;
			ckY = py;
			vidaJugador = vidaSalva;
			vidaJefe = jefeSalva;
			faseJefe = faseSalva;
			return;
		}
		entrarMapa(escena);
		ckX = px;
		ckY = py;
		vidaJugador = vidaSalva;
		vidaJefe = jefeSalva;
		faseJefe = faseSalva;
		if (cerdo != NULL) cerdo->ponerPies(px, py);
		for (int i = 0; i < nAct; i++) if (act[i].clase == 7) act[i].vida = vidaJefe;
		guardarV2();
	}

	string consumirCortePublico() { return consumirCorte(); }
	bool preguntaAbierta() { return finNivel && eleccionFinal == 0; }
	bool yaEligio() { return eleccionFinal != 0; }
	void elegirFinal(int opcion)
	{
		eleccionFinal = opcion == 1 ? 1 : 2;
		aviso = eleccionFinal == 1
			? "Bola de Nieve agradece la confianza y la rechaza: ningun lider debe estar por encima de las reglas."
			: "La asamblea conserva el voto de cada animal. Bola de Nieve acepta ayudar sin mandar solo.";
		guardarV2();
	}
	int getVidaJugador() { return vidaJugador; }
	int getVidaJefe() { return vidaJefe; }
	bool jefeVisible() { return escenaId == "n3_arena_final" && !finNivel; }
