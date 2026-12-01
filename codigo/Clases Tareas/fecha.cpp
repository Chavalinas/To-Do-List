#include "fecha.h"

#include <ctime>
#include <stdexcept>

using namespace std;

// Constructor: valida que la fecha exista antes de guardarla
Fecha::Fecha(int dia, int mes, int anio)
{
    if (!esValida(dia, mes, anio))
    {
        throw invalid_argument("Error: la fecha no existe.");
    }

    this->dia = dia;
    this->mes = mes;
    this->anio = anio;
}

// Funcion para obtener la fecha actual automaticamente
Fecha Fecha::hoy()
{
    time_t tiempoActual = time(nullptr);
    tm tiempoLocal;

#ifdef _WIN32
    localtime_s(&tiempoLocal, &tiempoActual);
#else
    localtime_r(&tiempoActual, &tiempoLocal);
#endif

    // tm_mon va de 0 a 11 y tm_year cuenta desde 1900
    return Fecha(
        tiempoLocal.tm_mday,
        tiempoLocal.tm_mon + 1,
        tiempoLocal.tm_year + 1900
    );
}

// Validaciones y formato (mm/dd/aaaa))
Fecha Fecha::desdeTexto(const string& texto) 
{
    size_t primeraBarra = texto.find('/');

    // si no hay una barra lanza error
    if (primeraBarra == string::npos)
    {
        throw invalid_argument("Error: la fecha debe tener el formato dd/mm/aaaa.");
    }

    size_t segundaBarra = texto.find('/', primeraBarra + 1);

    // si hay una barra pero no hay una segunda barra lanza error
    if (segundaBarra == string::npos)
    {
        throw invalid_argument("Error: la fecha debe tener el formato dd/mm/aaaa.");
    }

    // si existen mas de 2 barras lanza error
    if (texto.find('/', segundaBarra + 1) != string::npos)
    {
        throw invalid_argument("Error: la fecha debe tener el formato dd/mm/aaaa.");
    }

    string textoDia = texto.substr(0, primeraBarra);
    string textoMes = texto.substr(primeraBarra + 1, segundaBarra - primeraBarra - 1);
    string textoAnio = texto.substr(segundaBarra + 1);

    /* REVISION DE LA FECHA 
    - Día: no vacío y de 1 o 2 dígitos. "2" ✅, "02" ✅, "" ❌ (como en "/03/2027"), "123" ❌.
    - Mes: igual.
    - Año: exactamente 4 dígitos. "2027" ✅, "27" ❌.*/

    if (
        textoDia.empty() || textoDia.size() > 2 ||
        textoMes.empty() || textoMes.size() > 2 ||
        textoAnio.size() != 4
        )
    {
        throw invalid_argument("Error: la fecha debe tener el formato dd/mm/aaaa.");
    }

    // revisa que todo sea numero
    for (size_t i = 0; i < texto.size(); i++)
    {
        if (i == primeraBarra || i == segundaBarra)
        {
            continue;
        }

        if (texto[i] < '0' || texto[i] > '9')
        {
            throw invalid_argument("Error: la fecha solo puede tener numeros y '/'.");
        }
    }
    // fecha valida
    return Fecha(stoi(textoDia), stoi(textoMes), stoi(textoAnio));
}

// caso en años bisiestos 
bool Fecha::esBisiesto(int anio)
{
    // regla del año bisiesto (divisible entre 4, pero no entre 100, a menos que sea divisible entre 400)
    return (anio % 400 == 0) || (anio % 4 == 0 && anio % 100 != 0);
}

bool Fecha::esValida(int dia, int mes, int anio)
{   
    // rango de años y meses
    if (anio < 1 || anio > 9999 || mes < 1 || mes > 12)
    {
        return false;
    }

    // reacomodo de el numero de dias por mes
    int diasPorMes[] = {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31
    };

    if (esBisiesto(anio))
    {
        diasPorMes[1] = 29;
    }
    return dia >= 1 && dia <= diasPorMes[mes - 1];
}

int Fecha::obtenerDia() const
{
    return dia;
}

int Fecha::obtenerMes() const
{
    return mes;
}

int Fecha::obtenerAnio() const
{
    return anio;
}

// Sobrecarga de operador (Compara primero el año, luego el mes y al final el dia)
bool Fecha::operator<(const Fecha& otra) const
{
    if (anio != otra.anio)
    {
        return anio < otra.anio;
    }

    if (mes != otra.mes)
    {
        return mes < otra.mes;
    }

    return dia < otra.dia;
}

bool Fecha::operator==(const Fecha& otra) const
{
    return dia == otra.dia && mes == otra.mes && anio == otra.anio;
}

// Regresa "dd/mm/aaaa" agregando ceros a la izquierda
string Fecha::aTexto() const
{
    string texto = "";

    if (dia < 10)
    {
        texto += "0";
    }

    texto += to_string(dia) + "/";

    if (mes < 10)
    {
        texto += "0";
    }

    texto += to_string(mes) + "/";

    string textoAnio = to_string(anio);

    while (textoAnio.size() < 4)
    {
        textoAnio = "0" + textoAnio;
    }

    texto += textoAnio;

    return texto;
}