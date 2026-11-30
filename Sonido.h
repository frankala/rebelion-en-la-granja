#pragma once
// SI TE PREGUNTAN: aqui vive el audio. No es un personaje.
// juego.wav suena en bucle mientras caminas.
// juego_discurso.wav es el mismo piano, mas bajo. Al empezar un dialogo
// se cambia a ese archivo en el mismo segundo, para que no salte la nota.
// intro.wav y final.wav suenan una sola vez, junto con su GIF.
// detener apaga todo al saltar el GIF o al cerrar el nivel.

namespace RebelionGranja
{
	using namespace System;
	using namespace System::IO;
	using namespace System::Text;
	using namespace System::Windows::Forms;
	using namespace System::Runtime::InteropServices;

	public ref class Sonido abstract sealed
	{
	public:
		// discurso true: baja el piano. false: lo devuelve al volumen del nivel.
		static void nivel(bool discurso)
		{
			if (ambienteActivo) detener();
			if (enBucle && suenaBajo == discurso) return;
			if (!altoAbierto) altoAbierto = abrir(L"alto", L"juego.wav");
			if (!bajoAbierto) bajoAbierto = abrir(L"bajo", L"juego_discurso.wav");
			bool usarBajo = discurso && bajoAbierto;
			if (!usarBajo && !altoAbierto) return;
			int desde = 0;
			if (enBucle)
				desde = posicionDe(suenaBajo ? "bajo" : "alto");
			enBucle = true;
			sonar(usarBajo, desde);
			asegurarReloj();
			reloj->Start();
		}

		static void unaVez(String^ nombre)
		{
			detener();
			String^ ruta = buscar(nombre);
			if (ruta == nullptr) return;
			if (orden("open \"" + ruta + "\" type waveaudio alias cine") != 0) return;
			cineAbierto = true;
			orden("set cine time format milliseconds");
			orden("play cine");
		}

		// Reproduce la voz sobre el piano del nivel sin reiniciar la canción.
		static bool vozActiva()
		{
			if (!vozAbierta) return false;
			StringBuilder^ retorno = gcnew StringBuilder(32);
			mciEnviar("status voz mode", retorno, 32, IntPtr::Zero);
			return String::Equals(retorno->ToString()->Trim(), "playing");
		}

		static void vozRuta(String^ ruta)
		{
			if (String::IsNullOrEmpty(ruta) || !File::Exists(ruta)) return;
			cerrar(L"voz", vozAbierta);
			String^ tipo = String::Equals(Path::GetExtension(ruta), L".wav", StringComparison::OrdinalIgnoreCase) ? L" type waveaudio" : L"";
			if (orden("open \"" + ruta + "\"" + tipo + " alias voz") != 0) return;
			vozAbierta = true;
			orden("play voz");
		}

		static void pausarVoz(bool activo)
		{
			if (vozAbierta) orden(activo ? "pause voz" : "resume voz");
			if (fxAbierto) orden(activo ? "pause fx" : "resume fx");
		}

		static void vozSobreNivel(String^ nombre)
		{
			cerrar(L"voz", vozAbierta);
			String^ ruta = buscar(nombre);
			if (ruta == nullptr) return;
			if (orden("open \"" + ruta + "\" type waveaudio alias voz") != 0) return;
			vozAbierta = true;
			orden("set voz time format milliseconds");
			orden("play voz");
		}

		// Solo corta la voz de una cinematica. El piano del nivel sigue.
		static void cortarVoz()
		{
			cerrar(L"voz", vozAbierta);
			cerrar(L"cine", cineAbierto);
		}

		static void efecto(String^ nombre)
		{
			cerrar(L"fx", fxAbierto);
			String^ ruta = buscar(nombre);
			if (ruta == nullptr) return;
			if (orden("open \"" + ruta + "\" type waveaudio alias fx") != 0) return;
			fxAbierto = true;
			orden("play fx");
		}

		// Musica propia del combate o del duelo. No es Experience ni Richter.
		static void ambiente(String^ nombre)
		{
			detener();
			altoAbierto = abrir(L"alto", nombre);
			enBucle = altoAbierto;
			ambienteActivo = altoAbierto;
			suenaBajo = false;
			if (!altoAbierto) return;
			orden("play alto");
			asegurarReloj();
			reloj->Start();
		}

		static void pausar(bool activo)
		{
			pausado = activo;
			String^ alias = suenaBajo ? L"bajo" : L"alto";
			if (enBucle) orden((activo ? L"pause " : L"resume ") + alias);
			pausarVoz(activo);
			if (cineAbierto) orden(activo ? "pause cine" : "resume cine");
		}

		static void detener()
		{
			enBucle = false;
			ambienteActivo = pausado = false;
			if (reloj != nullptr) reloj->Stop();
			cerrar(L"alto", altoAbierto);
			cerrar(L"bajo", bajoAbierto);
			cerrar(L"cine", cineAbierto);
			cerrar(L"voz", vozAbierta);
			cerrar(L"fx", fxAbierto);
			suenaBajo = false;
		}

		// Duracion del WAV en milisegundos.
		static int milisegundos(String^ nombre)
		{
			String^ ruta = buscar(nombre);
			if (ruta == nullptr) return 0;
			try
			{
				FileStream^ fs = File::OpenRead(ruta);
				cli::array<unsigned char>^ buf = gcnew cli::array<unsigned char>(80);
				int n = fs->Read(buf, 0, 80);
				fs->Close();
				if (n < 44) return 0;
				int sr = BitConverter::ToInt32(buf, 24);
				int canales = BitConverter::ToInt16(buf, 22);
				int bits = BitConverter::ToInt16(buf, 34);
				int data = -1;
				for (int i = 12; i < n - 8; i++)
				{
					if (buf[i] == (unsigned char)'d' && buf[i + 1] == (unsigned char)'a'
						&& buf[i + 2] == (unsigned char)'t' && buf[i + 3] == (unsigned char)'a')
					{
						data = i;
						break;
					}
				}
				if (data < 0 || sr < 1 || canales < 1 || bits < 8) return 0;
				int bytes = BitConverter::ToInt32(buf, data + 4);
				int porSegundo = sr * canales * (bits / 8);
				if (porSegundo < 1) return 0;
				return (int)(1000.0 * bytes / porSegundo);
			}
			catch (Exception^)
			{
				return 0;
			}
		}

	private:
		static bool altoAbierto = false;
		static bool bajoAbierto = false;
		static bool cineAbierto = false;
		static bool vozAbierta = false;
		static bool fxAbierto = false;
		static bool enBucle = false;
		static bool suenaBajo = false;
		static bool ambienteActivo = false;
		static bool pausado = false;
		static Timer^ reloj;

		[DllImport("winmm.dll", CharSet = CharSet::Unicode, EntryPoint = "mciSendStringW")]
		static int mciEnviar(String^ comando, StringBuilder^ retorno, unsigned int largo, IntPtr ventana);

		static int orden(String^ comando)
		{
			StringBuilder^ retorno = gcnew StringBuilder(160);
			return mciEnviar(comando, retorno, 160, IntPtr::Zero);
		}

		static String^ buscar(String^ nombre)
		{
			if (String::IsNullOrEmpty(nombre)) return nullptr;
			String^ junto = Path::Combine(Application::StartupPath, "assets", "audio", nombre);
			if (File::Exists(junto)) return junto;
			String^ relativa = Path::Combine("assets", "audio", nombre);
			if (File::Exists(relativa)) return relativa;
			return nullptr;
		}

		static bool abrir(String^ alias, String^ nombre)
		{
			String^ ruta = buscar(nombre);
			if (ruta == nullptr) return false;
			if (orden("open \"" + ruta + "\" type waveaudio alias " + alias) != 0) return false;
			orden("set " + alias + " time format milliseconds");
			return true;
		}

		static void cerrar(String^ alias, bool% abierto)
		{
			if (!abierto) return;
			orden("stop " + alias);
			orden("close " + alias);
			abierto = false;
		}

		static int posicionDe(String^ alias)
		{
			StringBuilder^ retorno = gcnew StringBuilder(64);
			mciEnviar("status " + alias + " position", retorno, 64, IntPtr::Zero);
			int v = 0;
			Int32::TryParse(retorno->ToString()->Trim(), v);
			if (v < 0 || v > 99500) v = 0;
			return v;
		}

		// Cambia de archivo sin volver al segundo 0 de la cancion.
		static void sonar(bool bajo, int desde)
		{
			if (reloj != nullptr) reloj->Stop();
			String^ alias = bajo ? "bajo" : "alto";
			String^ otro = bajo ? "alto" : "bajo";
			orden("stop " + otro);
			if (desde > 0)
				orden("seek " + alias + " to " + desde.ToString());
			else
				orden("seek " + alias + " to start");
			orden("play " + alias);
			suenaBajo = bajo;
		}

		static void asegurarReloj()
		{
			if (reloj != nullptr) return;
			reloj = gcnew Timer();
			reloj->Interval = 40;
			reloj->Tick += gcnew EventHandler(&Sonido::alTick);
		}

		// El WAV ya trae el fade. Al llegar al final, vuelve al principio.
		static void alTick(Object^ sender, EventArgs^ e)
		{
			if (!enBucle || pausado) return;
			String^ alias = suenaBajo ? "bajo" : "alto";
			StringBuilder^ retorno = gcnew StringBuilder(32);
			mciEnviar("status " + alias + " mode", retorno, 32, IntPtr::Zero);
			if (String::Equals(retorno->ToString()->Trim(), "stopped"))
			{
				orden("seek " + alias + " to start");
				orden("play " + alias);
			}
		}
	};
}
