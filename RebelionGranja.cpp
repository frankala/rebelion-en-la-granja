#include "pch.h"
#include "FrmInicio.h"
// SI TE PREGUNTAN: este es el main. No crea el juego.
// Abre el menu FrmInicio. El juego nace cuando pulsas Iniciar.

using namespace System;
using namespace System::Windows::Forms;

[STAThread]
int main()
{
	Application::EnableVisualStyles();
	Application::SetCompatibleTextRenderingDefault(false);
	Application::Run(gcnew RebelionGranja::FrmInicio());
	return 0;
}
