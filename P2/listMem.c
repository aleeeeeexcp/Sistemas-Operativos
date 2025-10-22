#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <sys/mman.h>
#include <sys/shm.h>


typedef struct nodo{
    void * valor;
    char nombre[20];
    char tipo[20];
    int size;
    key_t clave;
    time_t fecha;
    struct nodo * sig;
} nodo;

#include "listMem.h"

nodo * CrearListaMem(){
    struct nodo * lista = NULL;
    return lista;
}

nodo * CrearItemMem(void * contenido, char nombre[], char tipo[], int size, key_t clave){
    struct nodo * auxiliar = NULL;
    auxiliar = (struct nodo *) malloc(sizeof(struct nodo));
    auxiliar->sig = NULL;
    auxiliar->valor = contenido;
    auxiliar->size = size;
    strcpy(auxiliar->tipo, tipo);
    strcpy(auxiliar->nombre, nombre);
    auxiliar->fecha = time(NULL);
    auxiliar->clave = clave;
    return auxiliar;
}

int InsertarItemMem(nodo ** lista, void * contenido, char nombre[], char tipo[], int size, key_t clave){
    if (*lista == NULL){
        *lista = (struct nodo *) malloc(sizeof(struct nodo));
        (*lista)->valor = contenido;
        (*lista)->sig = NULL;
        (*lista)->size = size;
        strcpy((*lista)->tipo, tipo);
        strcpy((*lista)->nombre, nombre);
        (*lista)->fecha = time(NULL);
        (*lista)->clave = clave;
        return 0;
    } else {
        struct nodo * auxiliar = *lista;
        struct nodo * item;
        while (auxiliar->sig != NULL){
            auxiliar = auxiliar->sig;
        }
        item = CrearItemMem(contenido, nombre, tipo, size, clave);
        auxiliar->sig = item;
        return 0;
    }
}

void ListarMem(nodo * lista, char tipo[]){
    int i = 1;
    nodo * auxiliar = lista;
    while(auxiliar!=NULL){
        if((tipo == NULL)||(strcmp(auxiliar->tipo, tipo)==0)){
                char aux [100];
                struct tm * tm = localtime(&(auxiliar->fecha));
                strftime(aux, 100, "%c", tm);
                printf("%p\t%d  %s  %s\n", auxiliar->valor, auxiliar->size, aux, auxiliar->tipo);
                
                if (strcmp(auxiliar->tipo, "mmap")==0) 
                   printf(" %s (fd: %d)",auxiliar->nombre, 1);
                if(strcmp(auxiliar->tipo, "shared memory")==0){
                    printf(" (clave:%d)", auxiliar->clave);
                    printf(" %s\n", aux);
                }
                    
                i++;
            }
            auxiliar = auxiliar->sig;
        }
        return;
    }

int BuscarClave(nodo * lista, key_t clave, char * tipo){
    nodo * auxiliar = lista;
    while(auxiliar != NULL){
        if ((strcmp(auxiliar->tipo, tipo)==0)&&(auxiliar->clave == clave)){
            return 1;
        }
        auxiliar = auxiliar->sig;
    }
    return 0;
}

void EliminarItemMem(nodo ** item){
    if((strcmp((*item)->tipo, "malloc")==0)){
        free((*item)->valor);
    } else if(strcmp((*item)->tipo, "mmap")==0){
        munmap((*item)->valor, (*item)->size);
    } else if(strcmp((*item)->tipo, "shared memory")==0){
        shmdt((*item)->valor);
    }
    free(*item);
}

int eliminarSize(nodo ** lista, int size, char * tipo){
    if(*lista!=NULL){
        nodo * auxiliar = *lista;
        if((strcmp(auxiliar->tipo, tipo)==0)&&(auxiliar->size == size)){
            *lista = auxiliar->sig;
            printf("deallocated %d at %p\n", auxiliar->size, auxiliar->valor);
            EliminarItemMem(&auxiliar);
            return 0;
        } else {
            nodo * anterior = *lista;
            auxiliar = auxiliar->sig;
            while(auxiliar!=NULL){
                if((strcmp(auxiliar->tipo, tipo)==0)&&(auxiliar->size == size)){
                    if(auxiliar->sig == NULL){
                        anterior->sig = NULL;
                        printf("deallocated %d at %p\n", auxiliar->size, auxiliar->valor);
                        EliminarItemMem(&auxiliar);
                    } else{
                        anterior->sig = auxiliar->sig;
                        printf("deallocated %d at %p\n", auxiliar->size, auxiliar->valor);
                        EliminarItemMem(&auxiliar);
                    }
                    return 0;
                }
                auxiliar = auxiliar->sig;
                anterior = anterior->sig;
            }
            printf("No hay reservas del tipo %s de tamaño %d\n", tipo, size);
            return 1;
        }
    } else {
        printf("No hay reservas de memoria\n");
        return 1;
    }
}

int eliminarNombre(nodo ** lista, char * nombre, char * tipo){
    if(*lista!=NULL){
        nodo * auxiliar = *lista;
        if((strcmp(auxiliar->tipo, tipo)==0)&&(strcmp(auxiliar->nombre, nombre)==0)){
            *lista = auxiliar->sig;
            printf("Bloque de la dirección %p desasignado (%s)\n", auxiliar->valor, auxiliar->tipo);
            EliminarItemMem(&auxiliar);
            return 0;
        } else {
            nodo * anterior = *lista;
            auxiliar = auxiliar->sig;
            while(auxiliar!=NULL){
                if((strcmp(auxiliar->tipo, tipo)==0)&&(strcmp(auxiliar->nombre, nombre)==0)){
                    if(auxiliar->sig == NULL){
                        anterior->sig = NULL;
                        printf("Bloque de la dirección %p desasignado (%s)\n", auxiliar->valor, auxiliar->tipo);
                        EliminarItemMem(&auxiliar);
                    } else{
                        anterior->sig = auxiliar->sig;
                        printf("Bloque de la dirección %p desasignado (%s)\n", auxiliar->valor, auxiliar->tipo);
                        EliminarItemMem(&auxiliar);
                    }
                    return 0;
                }
                auxiliar = auxiliar->sig;
                anterior = anterior->sig;
            }
            printf("No esta el fichero: %s mapeado en memoria\n", nombre);
            return 1;
        }
    } else {
        printf("No hay reservas de memoria\n");
        return 1;
    }
}

int eliminarDireccion(nodo ** lista, char * dir){
    if(*lista!=NULL){
        nodo * auxiliar = *lista;
        void * p = (void *) strtoul(dir, NULL, 16);
        if(p==auxiliar->valor){
            *lista = auxiliar->sig;
            printf("Bloque de la dirección %p desasignado (%s)\n", auxiliar->valor, auxiliar->tipo);
            EliminarItemMem(&auxiliar);
            return 0;
        } else {
            nodo * anterior = *lista;
            auxiliar = auxiliar->sig;
            while(auxiliar!=NULL){
                if(p==auxiliar->valor){
                    if(auxiliar->sig == NULL){
                        anterior->sig = NULL;
                        printf("Bloque de la dirección %p desasignado (%s)\n", auxiliar->valor, auxiliar->tipo);
                        EliminarItemMem(&auxiliar);
                    } else{
                        anterior->sig = auxiliar->sig;
                        printf("Bloque de la dirección %p desasignado (%s)\n", auxiliar->valor, auxiliar->tipo);
                        EliminarItemMem(&auxiliar);
                    }
                    return 0;
                }
                auxiliar = auxiliar->sig;
                anterior = anterior->sig;
            }
            printf("Direccion %s no reservada con malloc, mmap o shared\n", dir);
            return 1;
        }
    } else {
        printf("No hay reservas de memoria\n");
        return 1;
    }
}

int eliminarClave(nodo ** lista, key_t clave, char * tipo){
    if(*lista!=NULL){
        nodo * auxiliar = *lista;
        if((strcmp(auxiliar->tipo, tipo)==0)&&(auxiliar->clave == clave)){
            *lista = auxiliar->sig;
            printf("Bloque de la dirección %p desasignado (%s)\n", auxiliar->valor, auxiliar->tipo);
            EliminarItemMem(&auxiliar);
            return 0;
        } else {
            nodo * anterior = *lista;
            auxiliar = auxiliar->sig;
            while(auxiliar!=NULL){
                if((strcmp(auxiliar->tipo, tipo)==0)&&(auxiliar->clave == clave)){
                    if(auxiliar->sig == NULL){
                        anterior->sig = NULL;
                        printf("Bloque de la dirección %p desasignado(%s)\n", auxiliar->valor, auxiliar->tipo);
                        EliminarItemMem(&auxiliar);
                    } else{
                        anterior->sig = auxiliar->sig;
                        printf("Bloque de la dirección %p desasignado (%s)\n", auxiliar->valor, auxiliar->tipo);
                        EliminarItemMem(&auxiliar);
                    }
                    return 0;
                }
                auxiliar = auxiliar->sig;
                anterior = anterior->sig;
            }
            printf("No hay reservas del tipo %s con la clave %d\n", tipo, clave);
            return 1;
        }
    } else {
        printf("No hay reservas de memoria\n");
        return 1;
    }
}