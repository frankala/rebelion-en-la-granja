#pragma once
#include "DialogoVnai.h"

namespace RebelionGranja
{
	using namespace System;
	using namespace System::Collections::Generic;
	using namespace System::ComponentModel;
	using namespace System::Drawing;
	using namespace System::Windows::Forms;

	public ref class FrmOpcionesJuego sealed : public Form
	{
		ArchivosJuego^ archivos;
		CredencialesVnai^ credenciales;
		TextBox^ jugador = gcnew TextBox();
		TextBox^ clave = gcnew TextBox();
		ComboBox^ modelo = gcnew ComboBox();
		cli::array<NumericUpDown^>^ valores = gcnew cli::array<NumericUpDown^>(ParametrosJuego::Claves->Length);
		Label^ estado;
		Button^ listar;
		Button^ guardar;
		Button^ probar;
		Button^ borrar;
		BackgroundWorker^ consulta = gcnew BackgroundWorker();

		Label^ Etiqueta(String^ texto, int x, int y, int w)
		{
			auto etiqueta = gcnew Label();
			etiqueta->Text = texto;
			etiqueta->SetBounds(x, y, w, 26);
			Controls->Add(etiqueta);
			return etiqueta;
		}

		Button^ Boton(String^ texto, int x, int y, int w)
		{
			auto boton = gcnew Button();
			boton->Text = texto;
			boton->SetBounds(x, y, w, 34);
			boton->FlatStyle = FlatStyle::Flat;
			boton->BackColor = Color::FromArgb(81, 58, 42);
			Controls->Add(boton);
			return boton;
		}

		String^ ClaveActual()
		{
			String^ nueva = clave->Text->Trim();
			return nueva->Length == 0 ? credenciales->Clave : nueva;
		}

		void ConsultarModelos(Object^, EventArgs^)
		{
			String^ usar = ClaveActual();
			if (!CredencialesVnai::ClaveValida(usar))
			{
				estado->Text = L"Pega primero la clave de VNAI Pro.";
				return;
			}
			HabilitarConsulta(false);
			estado->Text = L"Consultando el catálogo de VNAI Pro…";
			consulta->RunWorkerAsync(usar);
		}

		void BuscarModelos(Object^, DoWorkEventArgs^ e)
		{
			auto acceso = dynamic_cast<CredencialesVnai^>(e->Argument);
			if (acceso != nullptr)
			{
				auto servicio = gcnew DialogoVnai(acceso, 1);
				String^ tipo = servicio->Evaluar(L"Yo las cubriré para que crucen por atrás.", 1);
				e->Result = tipo == L"completo" ? L"Conexión verificada. VNAI Pro respondió y la gallina aceptó la ayuda." :
					tipo != nullptr ? L"Conexión verificada. VNAI Pro respondió con una clasificación." : servicio->Estado;
				return;
			}
			e->Result = DialogoVnai::Modelos(safe_cast<String^>(e->Argument));
		}

		void MostrarModelos(Object^, RunWorkerCompletedEventArgs^ e)
		{
			if (IsDisposed) return;
			HabilitarConsulta(true);
			if (e->Error != nullptr)
			{
				estado->Text = L"No se pudo leer el catálogo. Revisa la clave, la conexión y los permisos del modelo.";
				return;
			}
			String^ prueba = dynamic_cast<String^>(e->Result);
			if (prueba != nullptr)
			{
				estado->Text = prueba;
				return;
			}
			String^ activo = modelo->Text;
			modelo->Items->Clear();
			for each (String^ id in safe_cast<cli::array<String^>^>(e->Result)) modelo->Items->Add(id);
			modelo->Text = activo;
			if (activo->Length == 0 && modelo->Items->Count == 1) modelo->SelectedIndex = 0;
			estado->Text = L"Catálogo recibido. Elige un modelo de chat rápido y guarda los cambios.";
		}

		void ProbarConexion(Object^, EventArgs^)
		{
			auto acceso = gcnew CredencialesVnai();
			acceso->Clave = ClaveActual();
			acceso->Modelo = modelo->Text->Trim();
			if (!acceso->Lista)
			{
				estado->Text = L"Introduce la clave y el ID del modelo antes de hacer la prueba.";
				return;
			}
			HabilitarConsulta(false);
			estado->Text = L"Enviando una respuesta de prueba a VNAI Pro…";
			consulta->RunWorkerAsync(acceso);
		}

		void BorrarClave(Object^, EventArgs^)
		{
			try
			{
				CredencialesVnai::Borrar();
				credenciales = gcnew CredencialesVnai();
				clave->Clear();
				modelo->Items->Clear();
				modelo->Text = L"";
				estado->Text = L"Clave eliminada. El juego usará el modo local hasta que guardes otra.";
			}
			catch (Exception^)
			{
				estado->Text = L"No se pudo eliminar la clave de VNAI Pro. Vuelve a intentarlo.";
			}
		}

		void GuardarCambios(Object^, EventArgs^)
		{
			auto parametros = gcnew ParametrosJuego();
			parametros->Jugador = jugador->Text->Trim();
			for (int i = 0; i < valores->Length; ++i) parametros->Valores[i] = Decimal::ToInt32(valores[i]->Value);
			if (!ParametrosJuego::NombreValido(parametros->Jugador))
			{
				estado->Text = L"Escribe un nombre de 1 a 24 caracteres.";
				return;
			}
			auto nuevas = gcnew CredencialesVnai();
			nuevas->Clave = ClaveActual();
			nuevas->Modelo = modelo->Text->Trim();
			bool guardarClave = clave->Text->Trim()->Length > 0 || nuevas->Modelo != (credenciales->Modelo == nullptr ? L"" : credenciales->Modelo);
			if (guardarClave && !nuevas->Lista)
			{
				estado->Text = L"Para activar VNAI Pro se necesita su clave y el ID de un modelo.";
				return;
			}
			try
			{
				archivos->GuardarParametros(parametros);
				ParametrosJuego::Actual = parametros;
				if (guardarClave) nuevas->Guardar();
				DialogResult = System::Windows::Forms::DialogResult::OK;
			}
			catch (Exception^ ex)
			{
				MessageBox::Show(this, ex->Message, L"No se pudo guardar la configuración",
					MessageBoxButtons::OK, MessageBoxIcon::Error);
			}
		}

		void HabilitarConsulta(bool habilitado)
		{
			listar->Enabled = habilitado;
			guardar->Enabled = habilitado;
			clave->Enabled = habilitado;
			modelo->Enabled = habilitado;
			probar->Enabled = habilitado;
			borrar->Enabled = habilitado;
		}

	public:
		FrmOpcionesJuego(ArchivosJuego^ almacenamiento)
		{
			archivos = almacenamiento;
			auto p = ParametrosJuego::Actual;
			if (p == nullptr) p = gcnew ParametrosJuego();
			try { credenciales = CredencialesVnai::Leer(); }
			catch (Exception^) { credenciales = gcnew CredencialesVnai(); }
			Text = L"Configuración";
			StartPosition = FormStartPosition::CenterParent;
			FormBorderStyle = System::Windows::Forms::FormBorderStyle::FixedDialog;
			ClientSize = System::Drawing::Size(570, 542);
			MinimizeBox = false;
			MaximizeBox = false;
			BackColor = Color::FromArgb(36, 27, 23);
			ForeColor = Color::FromArgb(249, 237, 215);

			Etiqueta(L"Nombre del jugador", 20, 23, 214);
			jugador->SetBounds(246, 20, 288, 23);
			jugador->Text = p->Jugador;
			jugador->MaxLength = 24;
			Controls->Add(jugador);
			cli::array<String^>^ nombres = gcnew cli::array<String^>{L"Vidas de Boxer", L"Herraduras de Boxer", L"Vidas en sigilo",
				L"Vidas en el duelo", L"Vidas de Napoleón", L"Consultas IA por partida"};
			for (int i = 0; i < nombres->Length; ++i)
			{
				int y = 53 + i * 33;
				Etiqueta(nombres[i], 20, y + 2, 210);
				auto campo = gcnew NumericUpDown();
				campo->Minimum = (Decimal)ParametrosJuego::Minimos[i];
				campo->Maximum = (Decimal)ParametrosJuego::Maximos[i];
				campo->Value = (Decimal)p->Valores[i];
				campo->SetBounds(246, y, 88, 24);
				valores[i] = campo;
				Controls->Add(campo);
			}
			Etiqueta(L"0 usa el modo local durante toda la partida.", 20, 253, 510);
			Etiqueta(L"VNAI Pro", 20, 287, 120)->ForeColor = Color::Khaki;
			Etiqueta(L"Clave de API", 20, 318, 112);
			clave->SetBounds(147, 313, 246, 24);
			clave->MaxLength = 512;
			clave->UseSystemPasswordChar = true;
			Controls->Add(clave);
			listar = Boton(L"Ver modelos", 406, 308, 128);
			listar->Click += gcnew EventHandler(this, &FrmOpcionesJuego::ConsultarModelos);
			Etiqueta(L"ID del modelo", 20, 353, 112);
			modelo->SetBounds(147, 348, 387, 27);
			modelo->MaxLength = 100;
			modelo->Text = credenciales->Modelo;
			Controls->Add(modelo);
			probar = Boton(L"Probar IA", 147, 383, 111);
			probar->Click += gcnew EventHandler(this, &FrmOpcionesJuego::ProbarConexion);
			borrar = Boton(L"Eliminar clave", 406, 383, 128);
			borrar->Click += gcnew EventHandler(this, &FrmOpcionesJuego::BorrarClave);
			estado = Etiqueta(credenciales->Lista ? L"Clave configurada. Probar IA envía una consulta breve." :
				L"Sin clave y modelo, los animales responden en modo local.", 20, 432, 516);
			estado->Height = 43;
			guardar = Boton(L"Guardar", 20, 490, 134);
			guardar->Click += gcnew EventHandler(this, &FrmOpcionesJuego::GuardarCambios);
			auto cerrar = Boton(L"Cancelar", 166, 490, 120);
			cerrar->DialogResult = System::Windows::Forms::DialogResult::Cancel;
			CancelButton = cerrar;
			AcceptButton = guardar;
			consulta->DoWork += gcnew DoWorkEventHandler(this, &FrmOpcionesJuego::BuscarModelos);
			consulta->RunWorkerCompleted += gcnew RunWorkerCompletedEventHandler(this, &FrmOpcionesJuego::MostrarModelos);
		}
	};

	public ref class FrmPuntajes sealed : public Form
	{
		static int Ordenar(RegistroPuntaje^ a, RegistroPuntaje^ b)
		{
			int puntos = b->Puntos.CompareTo(a->Puntos);
			return puntos == 0 ? b->FechaUtc.CompareTo(a->FechaUtc) : puntos;
		}

		static String^ Estado(ResultadoPartida r)
		{
			switch (r)
			{
			case ResultadoPartida::Completada: return L"Campaña completa";
			case ResultadoPartida::Capitulo: return L"Capítulo completo";
			case ResultadoPartida::Derrota: return L"Derrota";
			default: return L"Salida al menú";
			}
		}

	public:
		FrmPuntajes(List<RegistroPuntaje^>^ puntajes, RegistroPuntaje^ reciente)
		{
			Text = L"Puntajes de la granja";
			StartPosition = FormStartPosition::CenterParent;
			FormBorderStyle = System::Windows::Forms::FormBorderStyle::FixedDialog;
			ClientSize = System::Drawing::Size(704, 425);
			MinimizeBox = false;
			MaximizeBox = false;
			BackColor = Color::FromArgb(36, 27, 23);
			ForeColor = Color::FromArgb(249, 237, 215);
			auto titulo = gcnew Label();
			titulo->SetBounds(19, 19, 662, 34);
			titulo->Text = reciente == nullptr ? (puntajes->Count == 0 ? L"Todavía no hay partidas registradas." : L"Historial de partidas") :
				reciente->Jugador + L" ganó " + reciente->Puntos.ToString() + L" puntos en esta partida.";
			Controls->Add(titulo);
			auto tabla = gcnew ListView();
			tabla->SetBounds(19, 58, 666, 300);
			tabla->View = View::Details;
			tabla->FullRowSelect = true;
			tabla->MultiSelect = false;
			tabla->HeaderStyle = ColumnHeaderStyle::Nonclickable;
			tabla->BackColor = Color::FromArgb(45, 34, 27);
			tabla->ForeColor = Color::FromArgb(249, 237, 215);
			tabla->Columns->Add(L"Jugador", 151);
			tabla->Columns->Add(L"Puntos", 69);
			tabla->Columns->Add(L"Nivel", 58);
			tabla->Columns->Add(L"Resultado", 155);
			tabla->Columns->Add(L"Fecha y hora", 205);
			puntajes->Sort(gcnew Comparison<RegistroPuntaje^>(&FrmPuntajes::Ordenar));
			tabla->BeginUpdate();
			for each (RegistroPuntaje^ registro in puntajes)
			{
				auto fila = gcnew ListViewItem(registro->Jugador);
				fila->SubItems->Add(registro->Puntos.ToString());
				fila->SubItems->Add(registro->Capitulo.ToString());
				fila->SubItems->Add(Estado(registro->Resultado));
				fila->SubItems->Add(registro->FechaUtc.ToLocalTime().ToString(L"dd/MM/yyyy  HH:mm"));
				if (Object::ReferenceEquals(registro, reciente)) fila->BackColor = Color::FromArgb(92, 64, 36);
				tabla->Items->Add(fila);
			}
			tabla->EndUpdate();
			Controls->Add(tabla);
			auto volver = gcnew Button();
			volver->Text = L"Volver al menú";
			volver->SetBounds(19, 374, 158, 34);
			volver->BackColor = Color::FromArgb(81, 58, 42);
			volver->FlatStyle = FlatStyle::Flat;
			volver->DialogResult = System::Windows::Forms::DialogResult::OK;
			Controls->Add(volver);
			AcceptButton = volver;
			CancelButton = volver;
		}
	};
}
