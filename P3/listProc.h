#ifndef __LISTPROC_H__
#define __LISTPROC_H__

#define LENGTH 4096
#define MAXENT 100

typedef struct tipoNodo{
    pid_t pid;
    time_t fecha;
    int state;
    int status;
    char linea[MAXENT];
    int eliminado;
} tipoNodo;

typedef struct tipoLista{
    tipoNodo * elementos[LENGTH];
    int tamaño;
} tipoLista;

int ValorSenal(char * sen);

char *NombreSenal(int sen);

tipoLista * CrearListaProc();

void InsertarItemProc(tipoLista ** lista, pid_t pid, char * cmd[]);

int ListaVacia(tipoLista * lista);

void VaciarProcesos(tipoLista ** lista);

void EliminarListaProcesos(tipoLista ** lista);

void ListarProcesos(tipoLista ** lista);

void EliminarProcesosTerminados(tipoLista ** lista);

void EliminarSenalados(tipoLista ** lista);

int BuscarListarPid(tipoLista ** lista, int pidBuscado, int esperar);

int BuscarPid(tipoLista * lista, int pidBuscado);

void EliminarPid(tipoLista ** lista, int pidBuscado);

#endif
