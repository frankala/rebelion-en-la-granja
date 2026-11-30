	void reiniciarCapitulo()
	{
		fase = 0;
		vozRataHecha = false;
		vozCuervoHecha = false;
		for (int i = 0; i < 5; i++) vozCorral[i] = false;
		for (int i = 0; i < 4; i++) { grupoOk[i] = false; grupoVoz[i] = false; }
		grupoHabla = -1;
		esperandoTexto = false;
		pedirPlan = false;
		pedirDuelo = false;
		planYa = false;
		dueloYa = false;
		usoIaReal = false;
		vozPendiente = "";
		fxPendiente = "";
		objetivoN2 = 0;
		salud = 5;
		saludEnemigo = 4;
		herraduras = 6;
		anchoMundo = 2880;
		altoMundo = 720;
		enJones = false;
		pisoJones = 1;
		relojCombate = 0;
		derrota = false;
		victoria = false;
		boxer = NULL;
		granjero = NULL;
		accesoX = 5139;
		accesoY = 1050;
		accesoAncho = 339;
		accesoAlto = 76;
		vioHuellas = false;
		vioSacos = false;
		ambienteBoxer = false;
		ambienteNapoleon = false;
		llaveroEntregado = false;
		nAct = 0;
		vidaJugador = 5;
		vidaJefe = 5;
		faseJefe = 1;
		ckX = ckY = refugioX = refugioY = 0;
		invulJugador = 0;
		pulsoE = 0;
		panelRegla = 0;
		eleccionFinal = 0;
		golpeEmbestida = 0;
		protagonistaBola = false;
		tieneLlavero = false;
		almacenAbierto = false;
		jonesVencido = false;
		vioMuerteBoxer = false;
		herraduraSuelo = false;
		pildoraHallada = false;
		pestilloAbierto = false;
		muralVisto = false;
		cargaGolpe = 0;
		tieneCarga = false;
		cargaUsada = false;
		guardiaRota = false;
		n2completo = false;
		n3completo = false;
		esperaCine = false;
		granjaPedida = false;
		dueloPedido = false;
		votoPedido = false;
		cortePedido = "";
		escenaTrasCorte = "";
		for (int i = 0; i < 12; i++) cineVisto[i] = false;
		for (int i = 0; i < 16; i++) act[i].activo = false;
		for (int i = 0; i < 6; i++) tiro[i].vivo = false;
		mapaDirecto = nullptr;
		accionBoxer.soltar();
		efectoTiro.soltar();
		balaViva = 0;
		balaX = balaY = balaDx = balaDy = 0;
		ritmoEnemigo = 0;
		invulnerable = 0;
		pasoFx = 0;
		jonesYaDisparo = false;
		preTiro = 0;
		esperaVictoria = 0;
		checkpointX = 280;
		checkpointY = 560;
		golpesDuelo = 0;
		finNivel = false;
		esperaPlan = 0;
		iaUsos = 0;
		anclasListas = false;
		iaCacheClave = "";
		iaCacheTipo = "";
		for (int i = 0; i < 4; i++)
		{
			enojoG[i] = 0;
			miedoG[i] = 0;
			dudaG[i] = 0;
			entendeG[i] = 0;
			ultVar[i] = 0;
			poseCelda[i] = -1;
			poseTicks[i] = 0;
			ultEmo[i] = "";
		}
		for (int i = 0; i < 16; i++) { anclaX[i] = 0; anclaY[i] = 0; }
		cazador = NULL;
		jonesNpc = NULL;
		napoleonNpc = NULL;
		secuaz1 = NULL;
		secuaz2 = NULL;
	}

	void crearEscenasExtra()
	{
		Escena cabana;
		cabana.id = "cabana";
		cabana.nombre = "Cabana-almacen de Jones";
		cabana.fondo = "generado";
		cabana.minX = 140; cabana.minY = 250; cabana.maxX = 2740; cabana.maxY = 680;
		cabana.spawnX = 280; cabana.spawnY = 560;
		Pieza muro;
		muro.grupo = "arquitectura"; muro.nombre = "pared"; muro.archivo = "paja.png";
		muro.x = 1680; muro.y = 250; muro.ancho = 500; muro.alto = 160;
		muro.profundidad = 420; muro.puerta = -1;
		muro.colX = 1680; muro.colY = 250; muro.colAncho = 500; muro.colAlto = 150;
		cabana.piezas.push_back(muro);
		escenas.push_back(cabana);
		Escena duelo = cabana;
		duelo.id = "duelo";
		duelo.nombre = "Asamblea en el almacen";
		duelo.piezas.clear();
		duelo.spawnX = 640; duelo.spawnY = 540;
		escenas.push_back(duelo);
	}

	Bitmap^ pintarLugar(bool almacen)
	{
		Bitmap^ bmp = gcnew Bitmap(2880, 720, Imaging::PixelFormat::Format32bppPArgb);
		Graphics^ g = Graphics::FromImage(bmp);
		g->Clear(almacen ? Color::FromArgb(68, 46, 36) : Color::FromArgb(214, 156, 96));
		SolidBrush^ cielo = gcnew SolidBrush(almacen ? Color::FromArgb(48, 36, 30) : Color::FromArgb(232, 176, 112));
		g->FillRectangle(cielo, 0, 0, 2880, 430);
		delete cielo;
		SolidBrush^ suelo = gcnew SolidBrush(Color::FromArgb(104, 82, 54));
		g->FillRectangle(suelo, 0, 430, 2880, 290);
		delete suelo;
		if (!almacen)
		{
			SolidBrush^ casa = gcnew SolidBrush(Color::FromArgb(122, 74, 48));
			g->FillRectangle(casa, 1680, 180, 700, 280);
			delete casa;
			SolidBrush^ ventana = gcnew SolidBrush(Color::FromArgb(236, 196, 96));
			g->FillRectangle(ventana, 1900, 230, 90, 64);
			delete ventana;
			SolidBrush^ rampa = gcnew SolidBrush(Color::FromArgb(150, 116, 72));
			g->FillRectangle(rampa, 2360, 340, 300, 36);
			delete rampa;
			SolidBrush^ carreta = gcnew SolidBrush(Color::FromArgb(84, 52, 30));
			g->FillRectangle(carreta, 1480, 500, 240, 100);
			delete carreta;
			SolidBrush^ jaula = gcnew SolidBrush(Color::FromArgb(180, 180, 170));
			g->FillRectangle(jaula, 430, 470, 120, 70);
			delete jaula;
			SolidBrush^ grano = gcnew SolidBrush(Color::FromArgb(198, 166, 70));
			g->FillRectangle(grano, 2140, 480, 90, 54);
			g->FillRectangle(grano, 2240, 500, 90, 54);
			delete grano;
		}
		else
		{
			SolidBrush^ mesa = gcnew SolidBrush(Color::FromArgb(92, 58, 36));
			g->FillRectangle(mesa, 1080, 400, 520, 28);
			delete mesa;
			SolidBrush^ saco = gcnew SolidBrush(Color::FromArgb(186, 154, 64));
			g->FillRectangle(saco, 1500, 360, 70, 48);
			delete saco;
		}
		delete g;
		return bmp;
	}

	void guardarProgreso()
	{
		ofstream out(unir(carpeta, "progreso.txt").c_str());
		if (!out) return;
		if (esMapaNuevo()) { out.close(); guardarV2(); return; }
		out << "N1 " << fase << " " << (finNivel ? 1 : 0) << " ";
		for (int i = 0; i < 4; i++) out << (grupoOk[i] ? 1 : 0) << " ";
		for (int i = 0; i < 4; i++) out << enojoG[i] << " " << miedoG[i] << " " << dudaG[i] << " " << entendeG[i] << " ";
		for (int i = 0; i < 5; i++) out << (llaves[i] ? 1 : 0) << " ";
		for (int i = 0; i < 5; i++) out << (abiertas[i] ? 1 : 0) << " ";
		out << "\n";
	}

	void cargarProgreso()
	{
		ifstream in(unir(carpeta, "progreso.txt").c_str());
		if (!in) return;
		string marca;
		in >> marca;
		if (marca == "V2") { cargarV2(in); return; }
		int f = 0;
		if (marca == "N1") in >> f;
		else
		{
			f = atoi(marca.c_str());
			if (f >= 2) f = 1;
		}
		fase = f;
		if (marca != "N1")
		{
			fase = f >= 2 ? 1 : f;
			finNivel = false;
			terminado = false;
			if (fase == 1 && cerdo != NULL)
			{
				escenaId = "podio";
				cerdo->ponerPies(1100, 460);
				sentarAnimalesEnPodio();
				aviso = textoBoxer();
			}
			return;
		}
		int fin = 0;
		if (marca == "N1") in >> fin;
		finNivel = fin != 0;
		if (marca == "N1")
		{
			for (int i = 0; i < 4; i++) { int v = 0; in >> v; grupoOk[i] = v != 0; if (grupoOk[i]) poseCelda[i] = 4; }
			for (int i = 0; i < 4; i++) in >> enojoG[i] >> miedoG[i] >> dudaG[i] >> entendeG[i];
		}
		for (int i = 0; i < 5; i++) { int v = 0; in >> v; llaves[i] = v != 0; }
		for (int i = 0; i < 5; i++) { int v = 0; in >> v; abiertas[i] = v != 0; }
		terminado = false;
		if (fase >= 2) { iniciarCamino(); return; }
		if (finNivel) { fase = 1; escenaId = "podio"; sentarAnimalesEnPodio(); return; }
		if (fase <= 0) return;
		escenaId = "podio";
		if (cerdo != NULL) cerdo->ponerPies(1100, 460);
		sentarAnimalesEnPodio();
		fondoCocidoId = "";
		cortarCamara = true;
		aviso = textoBoxer();
	}

	void marcarPunto()
	{
		if (cerdo == NULL) return;
		checkpointX = cerdo->getPieX();
		checkpointY = cerdo->getPieY();
		guardarProgreso();
	}

	bool cercaPunto(int x, int y, int r)
	{
		int dx = cerdo->getPieX() - x;
		int dy = cerdo->getPieY() - y;
		return dx * dx + dy * dy <= r * r;
	}

	bool cercaDe(Cerdo* otro, int r)
	{
		if (otro == NULL || cerdo == NULL) return false;
		int dx = cerdo->getPieX() - otro->getPieX();
		int dy = cerdo->getPieY() - otro->getPieY();
		return dx * dx + dy * dy <= r * r;
	}

	void irHacia(Cerdo* quien, int tx, int ty)
	{
		if (quien == NULL) return;
		int dx = tx - quien->getPieX();
		int dy = ty - quien->getPieY();
		Direccion d = Ninguno;
		if (dx * dx + dy * dy > 24 * 24)
		{
			if (dx < 0) dx = -dx;
			if (dy < 0) dy = -dy;
			int sx = tx - quien->getPieX();
			int sy = ty - quien->getPieY();
			if (dx > dy) d = sx > 0 ? Derecha : Izquierda;
			else d = sy > 0 ? Abajo : Arriba;
		}
		quien->mover(d, 2880, 720);
	}

	void herirJugador()
	{
		if (invulnerable > 0 || cerdo == NULL) return;
		salud--;
		invulnerable = 28;
		fxPendiente = "fx_golpe.wav";
		if (salud > 0) return;
		salud = 5;
		cerdo->ponerPies(checkpointX, checkpointY);
		cortarCamara = true;
		aviso = "Te alcanzaron. Vuelves al ultimo punto y puedes reintentar.";
	}

	void combatir(Cerdo* enemigo)
	{
		if (enemigo == NULL || saludEnemigo <= 0) return;
		ritmoEnemigo++;
		if (ritmoEnemigo > 64) ritmoEnemigo = 0;
		if (ritmoEnemigo == 36) aviso = "Preparando el golpe. Apartate o cubrete.";
		if (ritmoEnemigo > 44) irHacia(enemigo, cerdo->getPieX(), cerdo->getPieY());
		else enemigo->mover(Ninguno, 2880, 720);
		if (ritmoEnemigo > 48 && cercaDe(enemigo, 46)) herirJugador();
		if (!balaViva) return;
		balaX += balaDx;
		balaY += balaDy;
		int dx = balaX - enemigo->getPieX();
		int dy = balaY - enemigo->getPieY();
		if (dx * dx + dy * dy < 46 * 46)
		{
			balaViva = 0;
			saludEnemigo--;
			fxPendiente = "fx_herradura.wav";
		}
		else if (balaX < 40 || balaX > 2840 || balaY < 40 || balaY > 680) balaViva = 0;
	}

	int grupoDe(Animal* animal)
	{
		if (animal == NULL) return -1;
		string n = animal->getNombre();
		if (n == "Vaca") return 0;
		if (n == "Gallina") return 1;
		if (n == "Oveja") return 2;
		if (animal->esCerdo()) return 3;
		return -1;
	}

	Animal* animalParaBoxer()
	{
		if (cerdo == NULL) return NULL;
		Animal* mejor = NULL;
		bool mejorPendiente = false;
		int mejorD = 0;
		for (Animal* animal : animales)
		{
			if (animal->getEscena() != escenaId) continue;
			int grupo = grupoDe(animal);
			if (grupo < 0) continue;
			int dx = cerdo->getPieX() - animal->getPieX();
			int dy = cerdo->getPieY() - animal->getPieY();
			int distancia = dx * dx + dy * dy;
			if (distancia > 130 * 130) continue;
			bool pendiente = !grupoOk[grupo];
			if (mejor == NULL || (pendiente && !mejorPendiente)
				|| (pendiente == mejorPendiente && distancia < mejorD))
			{
				mejor = animal;
				mejorPendiente = pendiente;
				mejorD = distancia;
			}
		}
		return mejor;
	}

	string textoBoxer()
	{
		if (esperandoTexto) return "Escribe tu respuesta y pulsa Enter. No hace falta una frase exacta.";
		int faltan = 0;
		for (int i = 0; i < 4; i++) if (!grupoOk[i]) faltan++;
		if (faltan == 0) return "Los cuatro grupos vienen. En un momento, el plan.";
		int grupo = grupoDe(animalParaBoxer());
		if (grupo >= 0 && !grupoOk[grupo])
		{
			const char* nombres[] = { "las vacas", "las gallinas", "las ovejas", "los cerditos" };
			return "E: hablar con " + string(nombres[grupo]);
		}
		return "Grupos por convencer: " + to_string(faltan) + ". Acercate y pulsa E.";
	}

	string textoCabana()
	{
		if (objetivoN2 <= 0) return "E junto a las aves: tienen que distraer a los hombres.";
		if (objetivoN2 == 1) return "E en el costado: las ratas abren si tu cubres el avance.";
		if (objetivoN2 == 2) return "E en la carreta: no puede salir con los marcados.";
		if (objetivoN2 == 3) return "E en los sacos: recuperen el grano.";
		if (objetivoN2 == 4) return "El guardian esta en el suelo. Espacio lanza una herradura. Vida " + to_string(salud);
		if (!jonesYaDisparo) return "Jones esta en la ventana. Aun no has disparado tu.";
		return "Jones disparo primero. Desarmalo. Vida " + to_string(salud) + ". Herraduras " + to_string(herraduras);
	}

	string textoDuelo()
	{
		return "Napoleon quiere las llaves y el grano. Esquiva y usa Espacio. Vida " + to_string(salud);
	}

	void hablarBoxer()
	{
		if (esperandoTexto || finNivel || esperaPlan != 0) return;
		Animal* mejor = animalParaBoxer();
		if (mejor == NULL)
		{
			aviso = "Busca a las vacas, las gallinas, las ovejas o los cerditos.";
			return;
		}
		int g = grupoDe(mejor);
		if (grupoOk[g])
		{
			aviso = "Este grupo ya viene con nosotros.";
			return;
		}
		grupoHabla = g;
		esperandoTexto = true;
		if (mejor != NULL && cerdo != NULL)
		{
			int dx = mejor->getPieX() - cerdo->getPieX();
			int dy = mejor->getPieY() - cerdo->getPieY();
			if (dx < 0) dx = -dx;
			if (dy < 0) dy = -dy;
			int sx = mejor->getPieX() - cerdo->getPieX();
			int sy = mejor->getPieY() - cerdo->getPieY();
			if (dx > dy) cerdo->mirarHacia(sx > 0 ? 3 : 2);
			else cerdo->mirarHacia(sy > 0 ? 0 : 1);
		}
		if (g == 0) aviso = "Si vamos a la cabana, quien protege a nuestras crias?";
		else if (g == 1) aviso = "Vi la escopeta junto a la puerta. Que haras si nos apuntan?";
		else if (g == 2) aviso = "Siempre hemos obedecido a Jones. Y si sin el todo empeora?";
		else aviso = "Me marcaron para la carreta. De verdad iremos juntos?";
		if (!grupoVoz[g])
		{
			grupoVoz[g] = true;
			if (g == 0) vozPendiente = "nivel1_voces/N1_21_VACA.wav";
			else if (g == 1) vozPendiente = "nivel1_voces/N1_22_GALLINA.wav";
			else if (g == 2) vozPendiente = "nivel1_voces/N1_23_OVEJA.wav";
			else vozPendiente = "nivel1_voces/N1_24_CERDITO.wav";
		}
	}

	static bool tienePalabra(const string& s, const char* w)
	{
		return s.find(w) != string::npos;
	}

	string normalizar(const string& bruto)
	{
		string limpio;
		for (size_t i = 0; i < bruto.size(); i++)
		{
			unsigned char c = (unsigned char)bruto[i];
			if (c == 0xC3 && i + 1 < bruto.size()) { i++; continue; }
			if (c >= 'A' && c <= 'Z') c = (unsigned char)(c - 'A' + 'a');
			if (c < 128) limpio.push_back((char)c);
		}
		return limpio;
	}

	bool cuidadoDelGrupo(const string& t, int grupo)
	{
		if (grupo == 0) return tienePalabra(t, "cria") || tienePalabra(t, "leche") || tienePalabra(t, "hambre") || tienePalabra(t, "peque") || tienePalabra(t, "vigil");
		if (grupo == 1) return tienePalabra(t, "escopeta") || tienePalabra(t, "ave") || tienePalabra(t, "carreta") || tienePalabra(t, "galli") || tienePalabra(t, "arriba");
		if (grupo == 2) return tienePalabra(t, "obed") || tienePalabra(t, "decid") || tienePalabra(t, "mand") || tienePalabra(t, "oveja");
		return tienePalabra(t, "marca") || tienePalabra(t, "familia") || tienePalabra(t, "atras") || tienePalabra(t, "cerdit") || tienePalabra(t, "contar");
	}

	// Respaldo sin red. Devuelve una clase, no una frase ni un archivo.
	string clasificarLocal(const string& bruto, int grupo)
	{
		string t = normalizar(bruto);
		int letras = 0;
		for (size_t i = 0; i < t.size(); i++) if (t[i] >= 'a' && t[i] <= 'z') letras++;
		if (letras < 8) return "sin_sentido";
		if (tienePalabra(t, "ya se fue") || tienePalabra(t, "jones ya") || tienePalabra(t, "ya salio")
			|| tienePalabra(t, "expuls") || tienePalabra(t, "mayor vive") || tienePalabra(t, "esta vivo")
			|| tienePalabra(t, "ya ganamos") || tienePalabra(t, "otra batalla"))
			return "contradiccion";
		if (tienePalabra(t, "matar") || tienePalabra(t, " mata") || tienePalabra(t, "idiota") || tienePalabra(t, "callate")
			|| tienePalabra(t, "inutil") || tienePalabra(t, "estupido") || tienePalabra(t, "abandon")
			|| tienePalabra(t, "corre solo") || tienePalabra(t, "vuelen directo") || tienePalabra(t, "obedece")
			|| tienePalabra(t, "no exager"))
			return "hostil";
		bool miedo = tienePalabra(t, "miedo") || tienePalabra(t, "temor") || tienePalabra(t, "tiro") || tienePalabra(t, "dispar") || tienePalabra(t, "asust");
		bool paso = tienePalabra(t, "iremos") || tienePalabra(t, "vamos") || tienePalabra(t, "junto") || tienePalabra(t, "delante")
			|| tienePalabra(t, "cubr") || tienePalabra(t, "acompan") || tienePalabra(t, "todos") || tienePalabra(t, "despues")
			|| tienePalabra(t, "plan") || tienePalabra(t, "rata") || tienePalabra(t, "quedar");
		bool cuidado = cuidadoDelGrupo(t, grupo) || tienePalabra(t, "proteg") || tienePalabra(t, "cuid");
		if (miedo && !paso) return "temor";
		if (cuidado && paso && cuidadoDelGrupo(t, grupo)) return "completo";
		if (paso && !cuidado) return "plan_sin_empatia";
		if (cuidado || miedo) return "parcial";
		return "sin_sentido";
	}

	System::String^ escaparJson(System::String^ texto)
	{
		if (texto == nullptr) return "";
		System::Text::StringBuilder^ s = gcnew System::Text::StringBuilder();
		for (int i = 0; i < texto->Length; i++)
		{
			wchar_t c = texto[i];
			if (c == '\\' || c == '"') s->Append("\\")->Append(c);
			else if (c == '\n' || c == '\r') s->Append(' ');
			else if (c == '\t') s->Append(' ');
			else s->Append(c);
		}
		return s->ToString();
	}

	System::String^ leerLineaIa(const string& linea, const char* nombre)
	{
		string marca = string(nombre) + "=";
		if (linea.size() < marca.size() || linea.compare(0, marca.size(), marca) != 0) return nullptr;
		string valor = linea.substr(marca.size());
		while (valor.size() > 0 && (valor[valor.size() - 1] == '\r' || valor[valor.size() - 1] == ' '))
			valor.erase(valor.size() - 1);
		return gcnew System::String(valor.c_str());
	}

	void leerConexionIa(System::String^% url, System::String^% claveApi, System::String^% modelo)
	{
		url = System::Environment::GetEnvironmentVariable("REBELION_IA_URL");
		claveApi = System::Environment::GetEnvironmentVariable("REBELION_IA_CLAVE");
		modelo = System::Environment::GetEnvironmentVariable("REBELION_IA_MODELO");
		ifstream in(unir(carpeta, "ia.txt").c_str());
		string linea;
		while (getline(in, linea))
		{
			if (linea.size() == 0 || linea[0] == '#') continue;
			System::String^ valor;
			if (System::String::IsNullOrEmpty(url) && (valor = leerLineaIa(linea, "url")) != nullptr) url = valor;
			if (System::String::IsNullOrEmpty(claveApi) && (valor = leerLineaIa(linea, "clave")) != nullptr) claveApi = valor;
			if (System::String::IsNullOrEmpty(modelo) && (valor = leerLineaIa(linea, "modelo")) != nullptr) modelo = valor;
		}
		if (System::String::IsNullOrEmpty(modelo)) modelo = "llama-3.1-8b-instant";
		if (System::String::IsNullOrEmpty(url) && !System::String::IsNullOrEmpty(claveApi))
			url = "https://api.groq.com/openai/v1/chat/completions";
	}

	string tipoEnRespuesta(System::String^ todo)
	{
		if (todo == nullptr) return "";
		int pos = todo->LastIndexOf("\"tipo\"");
		System::String^ resto = pos >= 0 ? todo->Substring(pos) : todo;
		const char* validos[7] = { "hostil", "sin_sentido", "temor", "parcial", "plan_sin_empatia", "completo", "contradiccion" };
		for (int i = 0; i < 7; i++)
		{
			System::String^ marca = "\"" + gcnew System::String(validos[i]) + "\"";
			if (resto->Contains(marca)) return validos[i];
		}
		return "";
	}

	// Pide una etiqueta a un modelo. No inventa la frase ni elige el archivo de voz.
	string consultarTipo(const string& bruto, int grupo)
	{
		if (iaUsos >= 40) return "";
		string texto = bruto.size() > 180 ? bruto.substr(0, 180) : bruto;
		string clave = to_string(grupo) + "|" + to_string(enojoG[grupo]) + "|" + normalizar(texto);
		if (clave == iaCacheClave && iaCacheTipo.size() > 0) return iaCacheTipo;
		System::String^ url;
		System::String^ claveApi;
		System::String^ modelo;
		leerConexionIa(url, claveApi, modelo);
		if (System::String::IsNullOrEmpty(url) || System::String::IsNullOrEmpty(claveApi)) return "";
		try
		{
			iaUsos++;
			System::Net::ServicePointManager::SecurityProtocol = System::Net::SecurityProtocolType::Tls12;
			System::Net::HttpWebRequest^ req = safe_cast<System::Net::HttpWebRequest^>(System::Net::WebRequest::Create(url));
			req->Method = "POST";
			req->ContentType = "application/json; charset=utf-8";
			req->Timeout = 4000;
			req->Headers->Add("Authorization", "Bearer " + claveApi);
			System::String^ animal = grupo == 0 ? "vaca" : grupo == 1 ? "gallina" : grupo == 2 ? "oveja" : "cerdito";
			System::String^ preocupacion = grupo == 0 ? "crias, alimento y proteccion al salir"
				: grupo == 1 ? "la escopeta, la carreta y una ruta segura para las aves"
				: grupo == 2 ? "miedo a desobedecer y decidir juntos despues"
				: "la marca de venta, su familia y no quedarse atras";
			System::String^ sistema = "Eres un clasificador. No escribas dialogo ni elijas archivos. "
				+ "Responde solo JSON {\"tipo\":\"CODIGO\"}. "
				+ "Codigos: hostil, sin_sentido, temor, parcial, plan_sin_empatia, completo, contradiccion. "
				+ "hostil es insulto, amenaza o abandono. contradiccion es decir que Jones ya se fue o que el Mayor sigue vivo. "
				+ "temor es miedo sin un paso concreto. parcial reconoce el problema y falta un paso. "
				+ "plan_sin_empatia tiene un plan pero ignora la preocupacion de este animal. "
				+ "completo cuida esa preocupacion y propone un paso colectivo. sin_sentido no responde al caso.";
			System::String^ usuario = "animal: " + animal
				+ ". preocupacion: " + preocupacion
				+ ". enojo: " + enojoG[grupo]
				+ ". intentos: " + (enojoG[grupo] + miedoG[grupo] + dudaG[grupo])
				+ ". texto: " + escaparJson(gcnew System::String(texto.c_str()));
			bool esGemini = url->Contains("generativelanguage.googleapis.com");
			bool sinPensar = esGemini && modelo->StartsWith("gemini-2.5") && !modelo->Contains("pro");
			System::String^ esfuerzo = esGemini ? (sinPensar ? ",\"reasoning_effort\":\"none\"" : ",\"reasoning_effort\":\"minimal\"") : "";
			int tope = esGemini && !sinPensar ? 80 : 40;
			System::String^ cuerpo = "{\"model\":\"" + escaparJson(modelo)
				+ "\",\"temperature\":0,\"max_tokens\":" + tope + esfuerzo + ","
				+ "\"response_format\":{\"type\":\"json_object\"},"
				+ "\"messages\":[{\"role\":\"system\",\"content\":\"" + escaparJson(sistema)
				+ "\"},{\"role\":\"user\",\"content\":\"" + usuario + "\"}]}";
			cli::array<unsigned char>^ bytes = System::Text::Encoding::UTF8->GetBytes(cuerpo);
			req->ContentLength = bytes->Length;
			System::IO::Stream^ entrada = req->GetRequestStream();
			entrada->Write(bytes, 0, bytes->Length);
			entrada->Close();
			System::Net::HttpWebResponse^ resp = safe_cast<System::Net::HttpWebResponse^>(req->GetResponse());
			System::IO::StreamReader^ lector = gcnew System::IO::StreamReader(resp->GetResponseStream());
			System::String^ todo = lector->ReadToEnd();
			lector->Close();
			resp->Close();
			string tipo = tipoEnRespuesta(todo);
			if (tipo.size() == 0) return "";
			iaCacheClave = clave;
			iaCacheTipo = tipo;
			return iaCacheTipo;
		}
		catch (System::Exception^) {}
		return "";
	}

	string nombreGrupo(int grupo)
	{
		if (grupo == 0) return "vaca";
		if (grupo == 1) return "gallina";
		if (grupo == 2) return "oveja";
		return "cerdito";
	}

	string textoDelClip(const string& relativo)
	{
		string base = carpeta;
		size_t corte = base.rfind("datos");
		if (corte != string::npos) base = base.substr(0, corte);
		string rutas[2];
		rutas[0] = unir(base, "assets\\audio\\nivel1_reacciones\\MANIFIESTO_REACCIONES.json");
		rutas[1] = "assets\\audio\\nivel1_reacciones\\MANIFIESTO_REACCIONES.json";
		string doc;
		for (int i = 0; i < 2 && doc.size() == 0; i++)
		{
			ifstream in(rutas[i].c_str());
			if (!in) continue;
			string linea;
			while (getline(in, linea)) doc += linea;
		}
		string marca = "\"archivo_wav\": \"" + relativo + "\"";
		size_t pos = doc.find(marca);
		if (pos == string::npos) return "";
		size_t texto = doc.find("\"texto\": \"", pos);
		if (texto == string::npos || texto > pos + 500) return "";
		texto += 10;
		string salida;
		for (size_t i = texto; i < doc.size(); i++)
		{
			if (doc[i] == '\\' && i + 1 < doc.size()) { salida.push_back(doc[i + 1]); i++; continue; }
			if (doc[i] == '"') break;
			salida.push_back(doc[i]);
		}
		return salida;
	}

	void elegirClip(int grupo, const string& tipo)
	{
		string emocion = "duda";
		int* contador = &dudaG[grupo];
		bool acepta = false;
		if (tipo == "hostil" || tipo == "contradiccion") { emocion = "enojo"; contador = &enojoG[grupo]; }
		else if (tipo == "temor") { emocion = "miedo"; contador = &miedoG[grupo]; }
		else if (tipo == "parcial") { emocion = "entendimiento"; contador = &entendeG[grupo]; }
		else if (tipo == "completo") { emocion = "aceptar"; acepta = true; }
		else if (tipo == "sin_sentido" && enojoG[grupo] >= 2) { emocion = "enojo"; contador = &enojoG[grupo]; }
		if (!acepta) *contador = *contador < 5 ? *contador + 1 : 5;
		int variante = acepta ? 1 : *contador;
		if (variante < 1) variante = 1;
		if (variante > 5) variante = 5;
		if (emocion == ultEmo[grupo] && variante == ultVar[grupo])
			variante = variante >= 5 ? 4 : variante + 1;
		ultEmo[grupo] = emocion;
		ultVar[grupo] = variante;
		poseCelda[grupo] = emocion == "duda" ? 0 : emocion == "enojo" ? 1 : emocion == "miedo" ? 2 : emocion == "entendimiento" ? 3 : 4;
		poseTicks[grupo] = acepta ? 100000 : 160;
		string numero = variante < 10 ? "0" + to_string(variante) : to_string(variante);
		string relativo = nombreGrupo(grupo) + "/" + emocion + "_" + numero + ".wav";
		vozPendiente = "nivel1_reacciones/" + relativo;
		string dicho = textoDelClip(relativo);
		aviso = dicho.size() > 0 ? dicho : "Escucha lo que dice.";
		if (!acepta && variante >= 5)
			aviso += " Pista: nombra su miedo y un paso que haremos juntos.";
		if (acepta)
		{
			grupoOk[grupo] = true;
			int listos = 0;
			for (int i = 0; i < 4; i++) if (grupoOk[i]) listos++;
			if (listos == 4 && !planYa)
			{
				planYa = true;
				esperaPlan = 1;
			}
		}
		guardarProgreso();
	}

	void responder(const string& bruto)
	{
		if (!esperandoTexto || grupoHabla < 0 || finNivel) return;
		string tipo = consultarTipo(bruto, grupoHabla);
		bool ia = tipo.size() > 0;
		if (!ia) tipo = clasificarLocal(bruto, grupoHabla);
		usoIaReal = ia;
		esperandoTexto = false;
		elegirClip(grupoHabla, tipo);
	}

	void actuarCapitulo()
	{
		if (fase == 3)
		{
			aviso = "Esquiva. Espacio lanza una herradura. No es para matar: es para abrir paso.";
			return;
		}
		if (objetivoN2 == 0 && cercaPunto(700, 500, 140))
		{
			objetivoN2 = 1;
			aviso = "Las aves alzan el vuelo y los hombres miran al cielo. Ahora el costado.";
			fxPendiente = "fx_ave.wav";
			marcarPunto();
			return;
		}
		if (objetivoN2 == 1 && cercaPunto(1200, 530, 140))
		{
			objetivoN2 = 2;
			aviso = "Las ratas abren el costado. Tu te quedas delante de las vacas.";
			fxPendiente = "fx_porton.wav";
			marcarPunto();
			return;
		}
		if (objetivoN2 < 2 && (cercaPunto(1600, 540, 110) || cercaPunto(2200, 500, 110)))
		{
			aviso = "Todavia no. Primero las aves y despues las ratas.";
			herirJugador();
			return;
		}
		if (objetivoN2 == 2 && cercaPunto(1600, 540, 150))
		{
			objetivoN2 = 3;
			aviso = "La carreta no sale. Los marcados se quedan en la granja.";
			fxPendiente = "fx_madera.wav";
			marcarPunto();
			return;
		}
		if (objetivoN2 == 3 && cercaPunto(2200, 500, 150))
		{
			objetivoN2 = 4;
			aviso = "El grano es nuestro. El amigo de Jones baja con el rifle de caza.";
			fxPendiente = "fx_grano.wav";
			saludEnemigo = 4;
			herraduras = 6;
			ritmoEnemigo = 0;
			if (cazador == NULL) cazador = new Cerdo(1460, 520);
			marcarPunto();
			return;
		}
		aviso = textoCabana();
	}

	void pasoDuelo()
	{
		if (napoleonNpc == NULL) napoleonNpc = new Cerdo(1680, 500);
		if (saludEnemigo <= 4)
		{
			if (secuaz1 == NULL) secuaz1 = new Cerdo(980, 430);
			if (secuaz2 == NULL) secuaz2 = new Cerdo(980, 620);
			irHacia(secuaz1, cerdo->getPieX(), cerdo->getPieY());
			irHacia(secuaz2, cerdo->getPieX(), cerdo->getPieY());
			if (cercaDe(secuaz1, 40) || cercaDe(secuaz2, 40)) herirJugador();
		}
		int antes = saludEnemigo;
		combatir(napoleonNpc);
		if (saludEnemigo < antes && saludEnemigo == 4)
			aviso = "Napoleon llama a quienes le tienen miedo. Sigue en pie.";
		if (saludEnemigo <= 0 && fase == 3)
		{
			fase = 4;
			aviso = "Napoleon cierra el puno sobre las llaves. Bola de Nieve sale herido. Boxer mira: Jones ya no esta, y otro manda.";
			fxPendiente = "fx_cerdos.wav";
			guardarProgreso();
		}
	}

	void pasoCapitulo()
	{
		if (invulnerable > 0) invulnerable--;
		if (fase == 3) { pasoDuelo(); return; }
		if (fase != 2) return;
		if (objetivoN2 == 4 && cazador != NULL)
		{
			combatir(cazador);
			if (saludEnemigo <= 0)
			{
				objetivoN2 = 5;
				preTiro = 0;
				jonesYaDisparo = false;
				saludEnemigo = 5;
				esperaVictoria = 0;
				if (jonesNpc == NULL) jonesNpc = new Cerdo(2480, 340);
				aviso = "El guardian suelta el rifle y huye. Jones sigue arriba.";
				marcarPunto();
			}
		}
		if (objetivoN2 == 5 && jonesNpc != NULL)
		{
			if (!jonesYaDisparo)
			{
				preTiro++;
				if (preTiro == 1) aviso = "Jones niega el grano y alza la escopeta hacia Boxer.";
				if (preTiro >= 45)
				{
					jonesYaDisparo = true;
					aviso = "El tiro rompe la madera de la carreta. Los animales se defienden.";
					fxPendiente = "fx_disparo.wav";
				}
				return;
			}
			combatir(jonesNpc);
			if (saludEnemigo <= 0 && !dueloYa)
			{
				esperaVictoria++;
				if (esperaVictoria == 1)
				{
					aviso = "Jones y sus amigos salen de la granja. El grano queda. Nadie vuelve a disparar.";
					fxPendiente = "fx_victoria.wav";
				}
				if (esperaVictoria > 90) { dueloYa = true; pedirDuelo = true; }
			}
		}
	}

	void dibujarCapitulo(Graphics^ g)
	{
		if (fase == 1)
		{
			Pen^ oro = gcnew Pen(Color::FromArgb(230, 214, 168, 72), 3);
			for (int i = 0; i < (int)animales.size(); i++)
			{
				int gr = grupoDe(animales[i]);
				if (gr < 0 || grupoOk[gr]) continue;
				if (animales[i]->getEscena() != escenaId) continue;
				g->DrawEllipse(oro, animales[i]->getPieX() - 28, animales[i]->getPieY() - 16, 56, 28);
			}
			delete oro;
		}
		if (fase == 2 && objetivoN2 >= 4 && objetivoN2 < 5)
			dibujarVivo(g, cazador, nullptr, atlasCazador, false);
		if (fase == 2 && objetivoN2 >= 5)
			dibujarVivo(g, jonesNpc, nullptr, atlasJones, false);
		if (fase == 3)
		{
			dibujarVivo(g, napoleonNpc, bmpCerdo, atlasNapoleon, false);
			dibujarVivo(g, secuaz1, bmpCerdo, atlasCerdo, false);
			dibujarVivo(g, secuaz2, bmpCerdo, atlasCerdo, false);
		}
		if (balaViva)
		{
			if (efectoTiro.enCurso())
				efectoTiro.dibujar(g, balaX, balaY, 72, 72);
		}
	}

	void sentarAnimalesEnPodio()
	{
		for (int i = 0; i < (int)animales.size(); i++)
			animales[i]->colocarEnPodio();
		for (int i = 0; i < 5; i++) abiertas[i] = true;
		anclasListas = false;
	}

	void iniciarBoxer()
	{
		fase = 1;
		terminado = false;
		escenaId = "podio";
		esperandoTexto = false;
		if (cerdo != NULL) cerdo->ponerPies(1100, 460);
		sentarAnimalesEnPodio();
		cortarCamara = true;
		fondoCocidoId = "";
		aviso = "El Mayor ya no esta. La carreta vendra al amanecer por los marcados. Quiero saber que os detiene.";
		anclasListas = false;
		guardarProgreso();
	}

	void iniciarFinNivel()
	{
		finNivel = true;
		fase = 1;
		esperandoTexto = false;
		esperaPlan = 0;
		aviso = "Fin del nivel 1. La promesa.";
		guardarProgreso();
	}

	void tickCierre()
	{
		if (esperaPlan == 0 || finNivel) return;
		if (!vozPendiente.empty() || RebelionGranja::Sonido::vozActiva()) return;
		if (esperaPlan == 1)
		{
			esperaPlan = 2;
			vozPendiente = "nivel1_voces/N1_25_BOXER.wav";
			aviso = "Escuche vuestro miedo. Iremos juntos y protegeremos a quien no pueda correr.";
			return;
		}
		esperaPlan = 0;
		pedirPlan = true;
	}

	void moverPodio()
	{
		if (!anclasListas)
		{
			for (int i = 0; i < (int)animales.size() && i < 16; i++)
			{
				anclaX[i] = animales[i]->getPieX();
				anclaY[i] = animales[i]->getPieY();
			}
			anclasListas = true;
		}
		for (int i = 0; i < (int)animales.size() && i < 16; i++)
		{
			int gr = grupoDe(animales[i]);
			if (gr < 0 || animales[i]->getEscena() != "podio") continue;
			if (poseTicks[gr] > 0 && !grupoOk[gr]) poseTicks[gr]--;
			bool quieto = grupoOk[gr] || poseTicks[gr] > 0 || (esperandoTexto && gr == grupoHabla);
			animales[i]->animarEspera(quieto, anclaX[i], anclaY[i]);
		}
	}

	bool dibujarPose(Graphics^ g, Animal* animal, int grupo)
	{
		Bitmap^ hoja = emocionHoja[grupo];
		if (hoja == nullptr || animal == NULL) return false;
		if (grupo == 3 && animal->getNombre() != "Cerdito") return false;
		int celda = grupoOk[grupo] ? 4 : poseCelda[grupo];
		if (celda < 0) celda = 0;
		if (celda > 4) celda = 4;
		int w = hoja->Width / 5;
		int h = hoja->Height;
		if (w < 1 || h < 1) return false;
		System::Drawing::Rectangle origen(celda * w, 0, w, h);
		System::Drawing::RectangleF destino((float)animal->getX(), (float)animal->getY(), (float)animal->getAncho(), (float)animal->getAlto());
		g->DrawImage(hoja, destino, origen, GraphicsUnit::Pixel);
		return true;
	}

	void tomarEmociones(Bitmap^ vaca, Bitmap^ gallina, Bitmap^ oveja, Bitmap^ cerdito)
	{
		emocionHoja[0] = vaca;
		emocionHoja[1] = gallina;
		emocionHoja[2] = oveja;
		emocionHoja[3] = cerdito;
	}

	void iniciarCabana()
	{
		fase = 2;
		escenaId = "cabana";
		objetivoN2 = 0;
		salud = 5;
		herraduras = 6;
		saludEnemigo = 4;
		jonesYaDisparo = false;
		dueloYa = false;
		pedirDuelo = false;
		balaViva = 0;
		checkpointX = 280;
		checkpointY = 560;
		if (cerdo != NULL) cerdo->ponerPies(280, 560);
		cortarCamara = true;
		fondoCocidoId = "";
		aviso = "Amanece. La cabana esta en esta misma granja. Las aves primero: pulsa E junto a ellas.";
		guardarProgreso();
	}

	void iniciarDuelo()
	{
		fase = 3;
		escenaId = "duelo";
		salud = 5;
		saludEnemigo = 8;
		herraduras = 8;
		balaViva = 0;
		ritmoEnemigo = 0;
		checkpointX = 640;
		checkpointY = 540;
		if (cerdo != NULL) cerdo->ponerPies(640, 540);
		if (napoleonNpc == NULL) napoleonNpc = new Cerdo(1680, 500);
		cortarCamara = true;
		fondoCocidoId = "";
		aviso = "Bola de Nieve quiere repartir el grano. Napoleon ya tiene la mano sobre las llaves.";
		guardarProgreso();
	}

	Bitmap^ cargarAccion(const string& relativa)
	{
		for (int i = 0; i < (int)cacheRuta.size(); i++)
			if (cacheRuta[i] == relativa) return cacheHoja[i];
		string base = carpeta;
		size_t corte = base.rfind("datos");
		if (corte != string::npos) base = base.substr(0, corte);
		string ruta = relativa;
		for (size_t i = 0; i < ruta.size(); i++) if (ruta[i] == '/') ruta[i] = '\\';
		ruta = unir(base, "assets\\niveles_2_3\\" + ruta);
		Bitmap^ bmp = nullptr;
		System::String^ archivo = gcnew System::String(ruta.c_str());
		if (System::IO::File::Exists(archivo)) bmp = gcnew Bitmap(archivo);
		else aviso = "Falta la hoja " + ruta;
		cacheRuta.push_back(relativa);
		cacheHoja.push_back(bmp);
		return bmp;
	}

	void nacerHerradura()
	{
		if (cerdo == NULL || herraduras <= 0) return;
		herraduras--;
		balaViva = 1;
		bool izquierda = cerdo->getDirAtlas() == 2;
		balaX = cerdo->getPieX() + (izquierda ? -36 : 36);
		balaY = cerdo->getPieY() - 40;
		balaDx = izquierda ? -18 : 18;
		balaDy = 0;
		efectoTiro.empezar(cargarAccion("sprites/acciones_64/efectos/herradura_proyectil_8x8_64.png"), fichaAccion("efectos/herradura_proyectil"), false, true);
		fxPendiente = "fx_herradura.wav";
	}

	void ponerSolido(Escena& e, const char* nombre, int x, int y, int w, int h)
	{
		Pieza p;
		p.grupo = "n2";
		p.nombre = nombre;
		p.archivo = "";
		p.x = x;
		p.y = y;
		p.ancho = w;
		p.alto = h;
		p.profundidad = 0;
		p.colX = x;
		p.colY = y;
		p.colAncho = w;
		p.colAlto = h;
		p.puerta = -1;
		e.piezas.push_back(p);
	}

	void iniciarCamino()
	{
		finNivel = false;
		fase = 2;
		vidaJugador = 5;
		herraduras = 6;
		protagonistaBola = false;
		cineVisto[0] = true;
		entrarMapa("n2_camino_alba");
	}

	bool pieEn(int x, int y, int w, int h)
	{
		if (cerdo == NULL) return false;
		int px = cerdo->getPieX();
		int py = cerdo->getPieY();
		return px >= x && px <= x + w && py >= y && py <= y + h;
	}

	void investigarCamino()
	{
		if (pieEn(535, 495, 115, 95))
		{
			vioHuellas = true;
			aviso = "Las huellas del carro van hacia la cabana. Jones se llevo el grano.";
			return;
		}
		if (pieEn(1110, 510, 105, 68))
		{
			vioSacos = true;
			aviso = "En los sacos esta el registro de venta. Algunos animales iban marcados.";
			return;
		}
		if (pieEn(1910, 478, 220, 130))
		{
			if (!vioHuellas || !vioSacos)
				aviso = "Antes de la puerta, mira las huellas y los sacos.";
			else
				aviso = "La cabana esta delante. Camina hasta la puerta y pulsa E.";
			return;
		}
		aviso = "Sigue las huellas. En este camino Boxer solo camina.";
	}

	void pasoCamino()
	{
		if (balaViva)
		{
			balaX += balaDx;
			balaY += balaDy;
			System::Drawing::Rectangle tiro(balaX - 12, balaY - 12, 24, 24);
			bool choco = balaX < 20 || balaX > anchoMundo - 20;
			Escena* e = buscarEscena(escenaId);
			if (e != NULL)
			{
				for (int i = 0; i < (int)e->piezas.size(); i++)
				{
					Pieza& p = e->piezas[i];
					System::Drawing::Rectangle solido(p.colX, p.colY, p.colAncho, p.colAlto);
					if (tiro.IntersectsWith(solido)) choco = true;
				}
			}
			if (choco)
			{
				balaViva = 0;
				efectoTiro.soltar();
			}
		}
		if (!ambienteNapoleon && cerdo != NULL && cerdo->getPieX() > 1700 && !RebelionGranja::Sonido::vozActiva())
		{
			ambienteNapoleon = true;
			string base = carpeta;
			size_t corte = base.rfind("datos");
			if (corte != string::npos) base = base.substr(0, corte);
			string voz = unir(base, "assets\\niveles_2_3\\audio\\voces_elevenlabs\\n2_camino_ambiente_napoleon.mp3");
			RebelionGranja::Sonido::vozRuta(gcnew System::String(voz.c_str()));
		}
	}

	void lanzarHerradura()
	{
		if (esMapaNuevo()) { atacarPrincipal(); return; }
		if (fase < 2 || esperandoTexto || finNivel) return;
		if (accionBoxer.enCurso()) return;
		if (herraduras <= 0) { aviso = "No quedan herraduras."; return; }
		if (balaViva) return;
		Bitmap^ hoja = cargarAccion("sprites/acciones_64/boxer/lanzar_herradura_8x8_64.png");
		if (hoja == nullptr) return;
		bool izquierda = cerdo != NULL && cerdo->getDirAtlas() == 2;
		accionBoxer.empezar(hoja, fichaAccion("boxer/lanzar_herradura"), izquierda, false);
	}

	void tomarJefes(Bitmap^ bola, Bitmap^ napoleon, Bitmap^ jones, Bitmap^ cazadorHoja)
	{
		atlasBola = bola;
		atlasNapoleon = napoleon;
		atlasJones = jones;
		atlasCazador = cazadorHoja;
	}

	bool enCamino() { return escenaId == "n2_camino_alba"; }
	bool enGranjaAnimal() { return escenaId == "n2_granja_animal"; }
	bool enExilio() { return escenaId == "n3_pueblo_exilio"; }
	int getPanelRegla() { return panelRegla; }
	int getTotalMandamientos() { return cantidadMandamientos; }
	string getEscenaId() { return escenaId; }
	int getFase() { return fase; }
	int getSalud() { return salud; }
	int getHerraduras() { return herraduras; }
	bool getEsperaTexto() { return esperandoTexto; }
	bool getUsoIa() { return usoIaReal; }
	bool enCreditos() { return finNivel; }
	string consumirVoz() { string s = vozPendiente; vozPendiente = ""; return s; }
	string consumirFx() { string s = fxPendiente; fxPendiente = ""; return s; }
	int getConvencidos()
	{
		int n = 0;
		for (int i = 0; i < 4; i++) if (grupoOk[i]) n++;
		return n;
	}
	bool hayPlan() { return pedirPlan; }
	bool consumirPlan() { bool v = pedirPlan; pedirPlan = false; return v; }
	bool consumirDuelo() { bool v = pedirDuelo; pedirDuelo = false; return v; }
