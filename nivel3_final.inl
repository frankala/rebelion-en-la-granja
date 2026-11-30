	bool enCorredorFinal() { return escenaId == "n3_corredor"; }
	bool enGranjaLibre() { return escenaId == "n3_granja_libre"; }
	bool tienePildoraActiva() { return tieneCarga; }
	int progresoCargaFinal() { return cargaFinalMs > 0 ? cargaFinalMs / 20 : 0; }

	void teclaEmbestidaFinal(bool abajo)
	{
		if (!abajo)
		{
			qFinalAbajo = false;
			cargaFinalMs = 0;
			return;
		}
		if (qFinalAbajo || !enCorredorFinal() || !tieneCarga || tramoEmbestida != 0 || esperaCine || vidaJefe <= 0) return;
		qFinalAbajo = true;
		cargaFinalMs = 1;
	}

	void prepararCorredorFinal()
	{
		pulsoE = 0;
		cerdo->cambiarRitmo(10);
		vidaJugador = 5;
		vidaJefe = 3;
		napoleonFinalY = 548;
		sentidoNapoleon = -1;
		relojTiroFinal = 0;
		relojPerrosFinal = 0;
		cantidadPerrosFinal = 0;
		tramoEmbestida = 0;
		teclaEmbestidaFinal(false);
		for (auto& perro : perrosFinal) perro.activo = false;
		if (tieneCarga)
			cerdo->cambiarTamano(136, 146);
		aviso = tieneCarga ? "Esquiva y avanza hasta Napoleon. Manten Q dos segundos."
			: "Boxer te entrego la pildora. Pulsa E para tomarla.";
	}

	void tomarPildoraFinal()
	{
		if (tieneCarga) return;
		tieneCarga = true;
		cerdo->cambiarTamano(136, 146);
		fxPendiente = "fx_llave.wav";
		aviso = "Bola de Nieve crecio. Manten Q durante dos segundos para embestir.";
		guardarV2();
	}

	void iniciarEmbestidaFinal()
	{
		origenEmbestidaX = cerdo->getPieX();
		origenEmbestidaY = cerdo->getPieY();
		metaEmbestidaX = System::Math::Min(anchoMundo - 52, origenEmbestidaX + 436);
		tramoEmbestida = 1;
		impactoEmbestidaFinal = false;
		cargaFinalMs = 0;
		cerdo->mirarHacia(3);
		accionBoxer.empezar(cargarAccion("sprites/acciones_64/bola_de_nieve/embestida_8x8_64.png"),
			fichaAccion("bola_de_nieve/embestida"), false, false);
		fxPendiente = "fx_paso.wav";
	}

	void avanzarEmbestidaFinal()
	{
		if (tramoEmbestida == 1)
		{
			int x = cerdo->getPieX();
			int nuevoX = System::Math::Min(metaEmbestidaX, x + 35);
			cerdo->ponerPies(nuevoX, origenEmbestidaY);
			if (!impactoEmbestidaFinal && x <= napoleonFinalX + 53 && nuevoX >= napoleonFinalX - 63
				&& abs(origenEmbestidaY - napoleonFinalY) <= 54 && vidaJefe > 0)
			{
				impactoEmbestidaFinal = true;
				vidaJefe--;
				fxPendiente = "fx_golpe.wav";
				aviso = "La embestida alcanzo a Napoleon.";
				if (vidaJefe == 0)
				{
					for (auto& perro : perrosFinal) perro.activo = false;
					for (auto& bala : tiro) bala.vivo = false;
				}
			}
			if (nuevoX == metaEmbestidaX)
			{
				tramoEmbestida = 2;
				cerdo->mirarHacia(2);
				accionBoxer.empezar(cargarAccion("sprites/acciones_64/bola_de_nieve/embestida_8x8_64.png"),
					fichaAccion("bola_de_nieve/embestida"), true, false);
			}
			return;
		}

		int x = System::Math::Max(origenEmbestidaX, cerdo->getPieX() - 38);
		cerdo->ponerPies(x, origenEmbestidaY);
		if (x != origenEmbestidaX) return;
		tramoEmbestida = 0;
		cerdo->mirarHacia(3);
		accionBoxer.soltar();
		if (vidaJefe == 0)
		{
			guardarV2();
			pedirCine("n3_festejo", "n3_granja_libre");
		}
		else if (!impactoEmbestidaFinal)
			aviso = "La embestida paso de largo. Alineate con Napoleon.";
	}

	void avanzarPerrosFinal()
	{
		relojPerrosFinal += 30;
		if (relojPerrosFinal >= 6500)
		{
			relojPerrosFinal -= 6500;
			cantidadPerrosFinal = cantidadPerrosFinal % 3 + 1;
			for (int i = 0; i < cantidadPerrosFinal; i++)
			{
				int linea = cantidadPerrosFinal == 1 ? 1
					: cantidadPerrosFinal == 2 ? i * 2 : i;
				perrosFinal[i] = { napoleonFinalX - 30, 476 + linea * 77, 690, 0, true };
			}
			aviso = "Napoleon llama a los perros. Cambia de carril.";
		}
		for (auto& perro : perrosFinal)
		{
			if (!perro.activo) continue;
			if (perro.avisoMs > 0)
			{
				perro.avisoMs -= 30;
				if (perro.avisoMs <= 0) fxPendiente = "fx_perros_final.wav";
				continue;
			}
			perro.x -= 18;
			perro.animMs = (perro.animMs + 30) % 360;
			if (perro.x < -120)
				perro.activo = false;
			else if (abs(perro.x - cerdo->getPieX()) <= 55 && abs(perro.y - cerdo->getPieY()) <= 30)
			{
				danarJugador();
				perro.activo = false;
			}
		}
	}

	void pasoCorredorFinal()
	{
		if (vidaJugador < 0)
		{
			entrarMapa("n3_corredor");
			aviso = "Vuelves a la entrada. Esquiva las balas y cambia de carril ante los perros.";
			return;
		}
		if (tramoEmbestida != 0)
			avanzarEmbestidaFinal();
		else if (qFinalAbajo && cargaFinalMs > 0)
		{
			cargaFinalMs += 30;
			if (cargaFinalMs >= 2000) iniciarEmbestidaFinal();
		}
		if (vidaJefe <= 0) return;
		napoleonFinalY += sentidoNapoleon * 3;
		if (napoleonFinalY <= 464 || napoleonFinalY >= 638) sentidoNapoleon = -sentidoNapoleon;
		relojTiroFinal += 30;
		if (relojTiroFinal >= 4000)
		{
			relojTiroFinal -= 4000;
			if (crearTiro(4, napoleonFinalX - 96, napoleonFinalY - alturaBalaFinal, -23, 0, 1, "perdigones", true))
				fxPendiente = "fx_disparo.wav";
		}
		avanzarPerrosFinal();
		moverTiros();
	}

	void dibujarCorredorFinal(Graphics^ g)
	{
		if (vidaJefe > 0)
		{
			Bitmap^ jefe = cargarAccion("sprites/napoleon_bipedo_final.png");
			if (jefe != nullptr)
				g->DrawImage(jefe, RectangleF(napoleonFinalX - 121.0f, napoleonFinalY - 182.0f, 220.0f, 190.0f));
			if (relojTiroFinal >= 3620)
			{
				Pen^ aviso = gcnew Pen(Color::FromArgb(135, 233, 132, 62), 3.0f);
				aviso->DashStyle = System::Drawing::Drawing2D::DashStyle::Dash;
				g->DrawLine(aviso, 85, napoleonFinalY - alturaBalaFinal, napoleonFinalX - 96, napoleonFinalY - alturaBalaFinal);
				delete aviso;
			}
		}
		Bitmap^ hoja = cargarAccion("sprites/perros_carrera_final.png");
		for (const auto& perro : perrosFinal)
		{
			if (!perro.activo) continue;
			if (perro.avisoMs > 0)
			{
				SolidBrush^ zona = gcnew SolidBrush(Color::FromArgb(92, 204, 100, 56));
				g->FillRectangle(zona, 90, perro.y - 18, napoleonFinalX - 120, 36);
				delete zona;
				continue;
			}
			if (hoja != nullptr)
			{
				int celda = perro.animMs / 90;
				int w = hoja->Width / 4;
				System::Drawing::Rectangle origen(celda * w, 217, w, 286);
				g->DrawImage(hoja, RectangleF(perro.x - 83.0f, perro.y - 67.0f, 166.0f, 75.0f), origen, GraphicsUnit::Pixel);
			}
		}
	}

