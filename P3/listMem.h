#ifndef __LISTMEM_H__
#define __LISTMEM_H__

#include <sys/mman.h>
#include <sys/shm.h>
typedef struct nodo * lista;

lista CrearListaMem();
int InsertarItemMem(lista *, void * contenido, char nombre[], char tipo[], int size, key_t clave);
void ListarMem(lista, char tipo[]);
int BuscarClave(lista, key_t clave, char * tipo);
int eliminarSize(lista *, int size, char * tipo);
int eliminarNombre(lista *, char * nombre, char * tipo);
int eliminarDireccion(lista *, char * dir);
int eliminarClave(lista *, key_t clave, char * tipo);

#endif
