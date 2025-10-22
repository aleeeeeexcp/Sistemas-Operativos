#include <stdlib.h>
#include <stdio.h>
#include <string.h>

//Constantes
#define LENGTH 100
#define NO_REPETIR "NO_REPETIR"

//Estructuras creadas
typedef struct nodo{
    char valor[LENGTH];
    struct nodo * sig;
} nodo;


#include "list.h"


//FUNCIONES
//Funcion que crea la lista
nodo * CrearLista(){
    struct nodo * lista = NULL;
    return lista;
}

//Funcion que crea un elemento del tipo nodo y le asigna un valor de sig igual a NULL para insertarlo al final
nodo * CrearItem(char * contenido){
    struct nodo * auxiliar = NULL;
    auxiliar = (struct nodo *) malloc(sizeof(struct nodo));
    auxiliar->sig = NULL;
    strcpy(auxiliar->valor, contenido);
    return auxiliar;
}

//Funcion que inserta un item al final de la lista
int InsertarItem(nodo ** lista, char * contenido){
    if (*lista == NULL){
        *lista = (struct nodo *) malloc(sizeof(struct nodo));
        strcpy((*lista)->valor, contenido);
        (*lista)->sig = NULL;
        return 0;
    } else {
        struct nodo * auxiliar = *lista;
        struct nodo * item;
        while (auxiliar->sig != NULL){
            auxiliar = auxiliar->sig;
        }
        item = CrearItem(contenido);
        auxiliar->sig = item;
        return 0;
    }
}

//Funcion que elimina un item y libera su memoria
void EliminarItem(nodo ** item){
    free(*item);
}

//Funcion que recorre la lista y va eliminando sus elementos
void EliminarLista(nodo ** lista){
    nodo * auxiliar = *lista;
    while((*lista)!= NULL){
        (*lista) = (*lista)->sig;
        EliminarItem(&auxiliar);
        auxiliar = (*lista);
    }
    (*lista) = NULL;
}

//Funcion que muestra por pantalla los elementos de la lista
void Listar(nodo * lista){
    int i = 1;
    nodo * auxiliar = lista;
    while(auxiliar!=NULL){
        printf("%d->%s\n", i, auxiliar->valor);
        auxiliar = auxiliar->sig;
        i++;
    }
    return;
}

void ListarN(nodo * lista, int posiciones){
    int i = 1;
    if(posiciones < 1){
        printf("Posicion no valida\n");
        return;
    } else {
        nodo * auxiliar = lista;
        for (i=1; i<= posiciones; i++){
            if(auxiliar!=NULL){
                printf("%d->%s\n", i, auxiliar->valor);
                auxiliar = auxiliar->sig;
            } else return;
        }
        return;
    }
}


void ListarMemoria(nodo * lista){
    int i = 1;
    nodo * auxiliar = lista;
    while(auxiliar!=NULL){
        printf("%s\n", auxiliar->valor);
        auxiliar = auxiliar->sig;
        i++;
    }
    return;
}

void ListarMemoriaN(nodo * lista, int posiciones){
    int i = 1;
    if(posiciones < 1){
        printf("Posicion no valida\n");
        return;
    } else {
        nodo * auxiliar = lista;
        for (i=1; i<= posiciones; i++){
            if(auxiliar!=NULL){
                printf("%s\n", auxiliar->valor);
                auxiliar = auxiliar->sig;
            } else return;
        }
        return;
    }
}

char * BuscarComando(nodo * lista, int posicion){
    int i = 1;
    if(posicion < 1){
        printf("Posicion no valida\n");
        return NO_REPETIR;
    } else {
        nodo * auxiliar = lista;
        while((auxiliar != NULL)&&(i<posicion)){
            auxiliar = auxiliar->sig;
            i++;
        }
        if (i==posicion){
            return auxiliar->valor;
        } else printf("Posicion no valida\n");
        return NO_REPETIR;
    }
}
