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
		for (int i = 0; i < 16; i++) { act[i].activo = false; act[i].anim.soltar(); }
		for (int i = 0; i < 6; i++) { tiro[i].vivo = false; tiro[i].anim.soltar(); }
		accionBoxer.soltar();
		balaViva = 0;
	}

	void sumarActor(int clase, int x, int y, int vida, int mira)
	{
		if (nAct >= 16) return;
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
		if (clase == 12) return "vaca";
		if (clase == 13 || clase == 15) return "oveja";
		if (clase == 14 || clase == 16) return "gallina";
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
		if (a.clase >= 12 && a.clase <= 16)
		{
			ponerAnim(a, "celebrar");
			return;
		}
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
		else if (modo == 7) accion = "tomar_escopeta";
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

	bool crearTiro(int tipo, int x, int y, int dx, int dy, int dueno, const char* hoja, bool bucle)
	{
		int i = huecoTiro();
		if (i < 0) return false;
		tiro[i].tipo = tipo;
		tiro[i].x = x;
		tiro[i].y = y;
		tiro[i].dx = dx;
		tiro[i].dy = dy;
		tiro[i].dueno = dueno;
		tiro[i].vivo = true;
		string id = string("efectos/") + hoja;
		tiro[i].anim.empezar(cargarAccion(string("sprites/acciones_64/efectos/") + hoja + "_8x8_64.png"), fichaAccion(id), false, true);
		tiro[i].vivo = tiro[i].anim.enCurso();
		if (!tiro[i].vivo) aviso = "Falta la hoja de " + id + ".";
		return tiro[i].vivo;
	}

	bool cuerpoTocado(int ax, int ay, int alto, int ancho, int x, int y)
	{
		return x >= ax - ancho - 18 && x <= ax + ancho + 18 && y >= ay - alto - 12 && y <= ay - 6;
	}

	bool cuerpoActor(const ActorN& a, int x, int y)
	{
		int alto = 96;
		int ancho = 34;
		if (a.clase == 8) { alto = 130; ancho = 48; }
		else if (a.clase == 7) { alto = faseJefe >= 2 ? 150 : 100; ancho = 42; }
		else if (a.clase == 4) { alto = 78; ancho = 40; }
		else if (a.clase >= 12) { alto = 80; ancho = 36; }
		return cuerpoTocado(a.x, a.y, alto, ancho, x, y);
	}

	bool cuerpoJugador(int x, int y)
	{
		if (cerdo == NULL) return false;
		int alto = protagonistaBola ? 96 : 130;
		int ancho = protagonistaBola ? 36 : 48;
		return cuerpoTocado(cerdo->getPieX(), cerdo->getPieY(), alto, ancho, x, y);
	}

	void soltarProyectilJugador()
	{
		if (cerdo == NULL || herraduras <= 0) return;
		bool izquierda = cerdo->getDirAtlas() == 2;
		int dir = izquierda ? -1 : 1;
		int x = cerdo->getPieX() + dir * 58;
		int y = cerdo->getPieY() - 74;
		if (puntoSolido(x, y)) y -= 28;
		if (!crearTiro(1, x, y, dir * 16, 0, 0, "herradura_proyectil", true)) return;
		herraduras--;
		fxPendiente = "fx_herradura.wav";
		aviso = "La herradura sale del casco. Quedan " + to_string(herraduras) + ".";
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
		if (a.clase == 10 || a.clase == 9 || a.clase == 11 || a.clase == 8 || a.clase >= 12) return;
		a.vida -= cuanto;
		if (a.clase == 7 && faseJefe < 3 && a.vida < 2) a.vida = 2;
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

	void ponerCaravana(int x, int y)
	{
		sumarActor(12, x, y, 1, 1);
		sumarActor(13, x + 54, y - 8, 1, 1);
		sumarActor(14, x + 108, y + 10, 1, 1);
		sumarActor(15, x + 162, y - 4, 1, 1);
		sumarActor(16, x + 216, y + 8, 1, 1);
	}

	void marcarHechosPrevios()
	{
		for (int i = 0; i < 5; i++) { llaves[i] = true; abiertas[i] = true; }
	}

	void prepararSelector(int capitulo)
	{
		finNivel = false;
		fase = 2;
		marcarHechosPrevios();
		if (capitulo == 2)
		{
			herraduras = 6;
			vidaJugador = 5;
			protagonistaBola = false;
			entrarMapa("n2_camino_alba");
			cineVisto[0] = false;
			pedirCine("n2_01", "");
			aviso = "Prueba del nivel 2. Los corrales ya estan abiertos y el grupo sigue a Boxer.";
			return;
		}
		jonesVencido = true;
		granjaPedida = true;
		n2completo = true;
		tieneLlavero = true;
		llaveroEntregado = true;
		almacenAbierto = true;
		pildoraHallada = true;
		muralVisto = true;
		panelRegla = 10;
		vidaJugador = 3;
		vidaJefe = 5;
		faseJefe = 1;
		protagonistaBola = true;
		entrarMapa("n3_pueblo_exilio");
		cineVisto[4] = false;
		cineVisto[5] = false;
		pedirCine("n3_00", "");
		aviso = "Prueba del nivel 3. Jones ya salio, el mural existe y faltan las dos pruebas del exilio.";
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
			sumarActor(10, 1500, 390, 1, 1);
			sumarActor(9, 1780, 590, 1, -1);
			ponerCaravana(420, 560);
			aviso = "El grupo liberado sigue a Boxer. Mira las huellas y los sacos; la puerta esta al fondo.";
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
			if (!jonesVencido)
			{
				sumarActor(3, 1760, 520, 4, -1);
				act[nAct - 1].modo = 7;
			}
			aviso = "Jones toma la escopeta del ropero. Despues apunta, dispara y recarga.";
		}
		else if (id == "n2_granja_animal")
		{
			asegurarEscena(id.c_str(), 90, 460, 2110, 660, 340, 550);
			cargarMapa("n2_granja_animal.png");
			protagonistaBola = false;
			sumarActor(7, 1180, 560, 9, -1);
			sumarActor(11, 980, 590, 1, 1);
			sumarActor(11, 1060, 600, 1, -1);
			ponerCaravana(620, 590);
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
			marcarHechosPrevios();
			vioHuellas = true;
			vioSacos = true;
			pestilloAbierto = true;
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
			pildoraHallada = true;
			granjaPedida = true;
			cineVisto[3] = false;
			pedirCine("n2_03", "n2_granja_animal");
			aviso = "P salta a la fundacion.";
			return;
		}
		if (escenaId == "n2_granja_animal")
		{
			pildoraHallada = true;
			muralVisto = true;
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
				pildoraHallada = true;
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
		if (a.clase >= 12 && a.clase <= 16)
		{
			if (cerdo == NULL) return;
			int slot = a.clase - 12;
			int metaX = cerdo->getPieX() - 78 - slot * 48;
			int metaY = cerdo->getPieY() + (slot % 2 == 0 ? 12 : -10);
			int antes = a.mira;
			if (a.x < metaX - 6) { a.x += 3; a.mira = 1; }
			else if (a.x > metaX + 6) { a.x -= 3; a.mira = -1; }
			if (a.y < metaY) a.y++;
			else if (a.y > metaY) a.y--;
			if (puntoSolido(a.x, a.y)) a.x = metaX > a.x ? a.x + 8 : a.x - 8;
			if (a.mira != antes) ponerAnim(a, "celebrar");
			return;
		}
		if (a.clase == 10)
		{
			int meta = 1860;
			if (a.x < meta) a.x += 3;
			a.y = 360 + (a.reloj % 40 < 20 ? -16 : 10);
			a.reloj++;
			if (a.modo == 0 && cerdo != NULL && cerdo->getPieX() > 1450)
			{
				empezarModo(i, 2);
				aviso = "El cuervo se mete por la ventana y distrae desde el aire.";
			}
			return;
		}
		if (a.clase == 9)
		{
			if (!pestilloAbierto && a.modo == 0 && cerdo != NULL && (cerdo->getPieX() > 1650 || (cerdo->getPieX() - a.x) * (cerdo->getPieX() - a.x) < 140 * 140))
				empezarModo(i, 2);
			if (a.modo == 2 && a.anim.terminadaYa())
			{
				a.modo = 6;
				pestilloAbierto = true;
				aviso = "La rata abre el pestillo lateral. La puerta ya puede ceder.";
			}
			return;
		}
		if (a.clase == 11) return;
		if (a.modo == 7)
		{
			if (a.anim.terminadaYa())
			{
				empezarModo(i, 0);
				if (a.clase == 3) aviso = "Jones ya tiene la escopeta. Busca cubierta antes del disparo.";
				if (a.clase == 7) aviso = "Napoleon queda en dos patas, con abrigo y escopeta. El tiro se anuncia.";
			}
			return;
		}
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
			bool impacto = false;
			if (tiro[i].dueno == 1 && cuerpoJugador(tiro[i].x, tiro[i].y))
			{
				danarJugador();
				impacto = true;
			}
			if (tiro[i].dueno == 0)
			{
				for (int k = 0; k < nAct; k++)
				{
					if (!act[k].activo || act[k].vida <= 0) continue;
					if (!cuerpoActor(act[k], tiro[i].x, tiro[i].y)) continue;
					danarActor(k, guardiaRota && act[k].clase == 7 ? 2 : 1);
					impacto = true;
					aviso = "La herradura alcanza el cuerpo.";
					break;
				}
			}
			if (impacto)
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
		if (accionBoxer.enCurso() && accionBoxer.cuadroActual() >= 28 && accionBoxer.cuadroActual() <= 44)
		{
			int dir = cerdo->getDirAtlas() == 2 ? -1 : 1;
			int hx = cerdo->getPieX() + dir * 70;
			int hy = cerdo->getPieY() - 62;
			for (int i = 0; i < nAct; i++)
			{
				if (!act[i].activo || act[i].vida <= 0) continue;
				if (!cuerpoActor(act[i], hx, hy)) continue;
				if (cargaGolpe == 1)
				{
					danarActor(i, 2);
					if (act[i].clase == 7) guardiaRota = true;
					cargaGolpe = 2;
					aviso = "La pildora conecta. La guardia de Napoleon se abre.";
				}
				else if (golpeEmbestida == 0)
				{
					danarActor(i, guardiaRota && act[i].clase == 7 ? 2 : 1);
					golpeEmbestida = 1;
				}
			}
		}
		if (!accionBoxer.enCurso())
		{
			if (cargaGolpe == 1)
			{
				cargaUsada = true;
				aviso = "La carga paso de largo. Napoleon sigue en guardia.";
			}
			else if (cargaGolpe == 2) cargaUsada = true;
			cargaGolpe = 0;
			golpeEmbestida = 0;
		}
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
			if (quieto)
			{
				if (!pildoraHallada)
				{
					pildoraHallada = true;
					aviso = "Boxer guarda la pildora de la caja veterinaria. No la usa todavia.";
				}
				granjaPedida = true;
				pedirCine("n2_03", "n2_granja_animal");
			}
		}
		if (escenaId == "n3_arena_final" && !finNivel)
		{
			for (int i = 0; i < nAct; i++) if (act[i].clase == 7) vidaJefe = act[i].vida;
			if (faseJefe == 1 && vidaJefe <= 2 && vidaJefe > 0)
			{
				faseJefe = 2;
				aviso = "Con dos vidas, Napoleon se alza, se pone el abrigo y toma la escopeta.";
				for (int i = 0; i < nAct; i++) if (act[i].clase == 7) empezarModo(i, 7);
			}
			bool escoltasFuera = true;
			bool napoleonListo = true;
			for (int i = 0; i < nAct; i++)
			{
				if ((act[i].clase == 5 || act[i].clase == 6) && act[i].vida > 0) escoltasFuera = false;
				if (act[i].clase == 7 && act[i].modo == 7) napoleonListo = false;
			}
			if (faseJefe >= 2 && napoleonListo && !vioMuerteBoxer)
			{
				for (int i = 0; i < nAct; i++)
					if (act[i].clase == 8 && act[i].marca == 0)
					{
						act[i].marca = 1;
						empezarModo(i, 2);
						aviso = "Boxer entra y derriba a los escoltas. Sigue con su tamano.";
					}
			}
			if (faseJefe == 2 && escoltasFuera && napoleonListo && !vioMuerteBoxer)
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
		for (int i = 0; i < nAct; i++)
			if (act[i].activo && !(act[i].clase == 9 && act[i].modo == 0)) act[i].anim.avanzar(milis);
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
		if (herraduras <= 0) { aviso = "No quedan herraduras. Cubrete y usa la embestida."; return; }
		if (huecoTiro() < 0) return;
		bool izquierda = cerdo->getDirAtlas() == 2;
		accionBoxer.empezar(cargarAccion("sprites/acciones_64/boxer/lanzar_herradura_8x8_64.png"), fichaAccion("boxer/lanzar_herradura"), izquierda, false);
	}

	void usarEmbestida()
	{
		if (!esMapaNuevo() || esperaCine || finNivel || accionBoxer.enCurso() || cerdo == NULL) return;
		bool izquierda = cerdo->getDirAtlas() == 2;
		if (protagonistaBola && tieneCarga && !cargaUsada && cargaGolpe == 0)
		{
			cargaGolpe = 1;
			accionBoxer.empezar(cargarAccion("sprites/acciones_64/bola_de_nieve/carga_herradura_8x8_64.png"), fichaAccion("bola_de_nieve/carga_herradura"), izquierda, false);
			aviso = "Bola de Nieve carga la pildora. El dano llega solo si el cuerpo conecta.";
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
				else if (panelRegla == 2) aviso = "3. El alimento es de todos. 4. Ningun animal matara ni alzara armas contra otro.";
				else if (panelRegla == 3) aviso = "5. La casa de Jones queda cerrada salvo acuerdo. 6. Nadie gobierna por miedo.";
				else if (panelRegla == 4) aviso = "7. Los perros protegen a todos. 8. Nadie oculta grano ni documentos.";
				else
				{
					muralVisto = true;
					aviso = "9. Las reglas cambian con el voto de todos. 10. Nadie vale mas por su fuerza. Napoleon se lleva a los cachorros negros. La escopeta queda sellada.";
				}
				return;
			}
			if (pieEn(1870, 500, 200, 140))
			{
				if (panelRegla < 5) aviso = "Lee el mural completo. E lo avanza de dos acuerdos en dos.";
				else pedirCine("n3_00", "");
				return;
			}
		}
		else if (escenaId == "n2_cabana_piso2")
		{
			if (pieEn(340, 400, 240, 140))
			{
				if (!pildoraHallada)
				{
					pildoraHallada = true;
					aviso = "Caja veterinaria de Jones: pildora para toros de lidia. Boxer la guarda.";
					guardarV2();
				}
				else aviso = "La caja ya esta vacia. La pildora sigue con Boxer.";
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
		else if (escenaId == "n3_arena_final" && herraduraSuelo && pieEn(900, 500, 280, 160))
		{
			herraduraSuelo = false;
			tieneCarga = true;
			cargaUsada = false;
			aviso = "Bola de Nieve recoge la pildora. Q la carga una vez; no crece y no gana solo.";
			if (!dueloPedido) { dueloPedido = true; pedirCine("n3_duelo", ""); }
			guardarV2();
		}
	}

	void dibujarNivel23(Graphics^ g)
	{
		for (int i = 0; i < nAct; i++)
		{
			if (!act[i].activo) continue;
			int w = 132, h = 164;
			if (act[i].clase == 8) { w = 176; h = 164; }
			else if (act[i].clase == 7) { w = faseJefe >= 2 ? 150 : 132; h = faseJefe >= 2 ? 188 : 150; }
			else if (act[i].clase == 4) { w = 128; h = 104; }
			else if (act[i].clase == 11) { w = 62; h = 48; }
			else if (act[i].clase == 10) { w = 110; h = 78; }
			else if (act[i].clase == 9) { w = 64; h = 46; }
			else if (act[i].clase >= 12) { w = 116; h = 96; }
			act[i].anim.dibujar(g, act[i].x, act[i].y, w, h);
			if (act[i].clase == 4 && escenaId == "n3_perimetro_sigilo" && act[i].vida > 0)
			{
				Pen^ vista = gcnew Pen(Color::FromArgb(110, 210, 40, 40), 10);
				int x2 = act[i].x + act[i].mira * 260;
				g->DrawLine(vista, act[i].x, act[i].y - 36, x2, act[i].y - 36);
				delete vista;
			}
		}
		for (int i = 0; i < 6; i++)
			if (tiro[i].vivo) tiro[i].anim.dibujar(g, tiro[i].x, tiro[i].y, 96, 96);
		Font^ marca = gcnew Font(L"Georgia", 13, FontStyle::Bold);
		SolidBrush^ oroB = gcnew SolidBrush(Color::FromArgb(240, 232, 190, 96));
		if (herraduraSuelo)
		{
			SolidBrush^ pildora = gcnew SolidBrush(Color::FromArgb(230, 236, 236, 210));
			g->FillEllipse(pildora, 1040, 548, 34, 16);
			g->DrawString(L"E  pildora", marca, oroB, 1008.0f, 520.0f);
			delete pildora;
		}
		if (escenaId == "n2_camino_alba")
		{
			if (!vioHuellas) g->DrawString(L"E  huellas", marca, oroB, 520.0f, 470.0f);
			if (!vioSacos) g->DrawString(L"E  sacos", marca, oroB, 1088.0f, 470.0f);
			if (vioHuellas && vioSacos) g->DrawString(L"E  puerta", marca, oroB, 1880.0f, 470.0f);
		}
		else if (escenaId == "n2_cabana_piso1")
		{
			if (!almacenAbierto) g->DrawString(L"E  almacen", marca, oroB, 1120.0f, 470.0f);
			else g->DrawString(L"E  escalera", marca, oroB, 1880.0f, 470.0f);
		}
		else if (escenaId == "n2_cabana_piso2" && !pildoraHallada)
			g->DrawString(L"E  caja", marca, oroB, 360.0f, 390.0f);
		else if (escenaId == "n2_granja_animal")
			g->DrawString(L"E  mural", marca, oroB, 1120.0f, 450.0f);
		else if (escenaId == "n3_pueblo_exilio")
		{
			if (!pruebaPlano) g->DrawString(L"E  plano", marca, oroB, 620.0f, 500.0f);
			if (!pruebaLibro) g->DrawString(L"E  libro", marca, oroB, 1280.0f, 500.0f);
			if (pruebaPlano && pruebaLibro) g->DrawString(L"E  salir", marca, oroB, 1860.0f, 470.0f);
		}
		delete marca;
		delete oroB;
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
			tieneCarga = false;
			cargaUsada = false;
			for (int i = 0; i < nAct; i++) if (act[i].clase == 8) empezarModo(i, 6);
			aviso = "Boxer queda tendido y deja la pildora. Recogela con E. No cambia de tamano.";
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
		out << " " << (pildoraHallada ? 1 : 0) << " " << (pestilloAbierto ? 1 : 0) << " " << (muralVisto ? 1 : 0);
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
		int extra1 = 0, extra2 = 0, extra3 = 0;
		if (in >> extra1) pildoraHallada = extra1 != 0;
		if (in >> extra2) pestilloAbierto = extra2 != 0;
		if (in >> extra3) muralVisto = extra3 != 0;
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

	string getContextoNuevo()
	{
		if (escenaId == "n2_camino_alba")
		{
			if (!vioHuellas) return "E en las huellas del carro.";
			if (!vioSacos) return "E en los sacos: animales marcados para la venta.";
			return "E en la puerta de la cabana, al fondo a la derecha.";
		}
		if (escenaId == "n2_cabana_piso1")
		{
			if (!tieneLlavero) return "Tres hombres distintos. El del llavero lo entrega al caer.";
			if (!almacenAbierto) return "E abre el almacen. La escalera sigue cerrada.";
			return "E en la escalera de la derecha para subir.";
		}
		if (escenaId == "n2_cabana_piso2")
		{
			if (!jonesVencido) return "Jones carga el arma, dispara y recarga. Cubrete.";
			if (!pildoraHallada) return "E en la caja veterinaria. Boxer guarda la pildora.";
			return "Jones huye. La granja espera al amanecer.";
		}
		if (escenaId == "n2_granja_animal")
		{
			if (panelRegla < 5) return "E en el mural: diez acuerdos, de dos en dos.";
			return "E al fondo. Despues vienen los meses y el exilio.";
		}
		if (escenaId == "n3_pueblo_exilio")
		{
			if (!pruebaPlano && !pruebaLibro) return "E: plano del molino y libro del grano.";
			if (!pruebaPlano) return "Falta el plano con la letra de Bola de Nieve.";
			if (!pruebaLibro) return "Falta el libro del grano firmado por Napoleon.";
			return "E en la salida. Ya estan las dos pruebas.";
		}
		if (escenaId == "n3_perimetro_sigilo")
			return "Perros negros. Carro, seto y pacas cortan su vista.";
		if (escenaId == "n3_arena_final")
		{
			if (herraduraSuelo) return "E recoge la pildora junto a Boxer.";
			if (faseJefe < 2) return "Napoleon embiste en cuatro patas. A dos vidas cambia.";
			if (!vioMuerteBoxer) return "Napoleon va en dos patas y con escopeta.";
			if (tieneCarga && !cargaUsada) return "Q carga la pildora. Solo dana si conecta.";
			return "Derrota a Napoleon jugando. El voto espera la victoria.";
		}
		return "E interactua. Espacio ataca. Q embiste.";
	}
