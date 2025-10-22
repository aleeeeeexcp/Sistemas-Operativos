#ifndef __LIST_H__
#define __LIST_H__
typedef struct nodo * lista;

lista CrearLista();
int InsertarItem(lista *, char * contenido);
void EliminarLista(lista *);
void Listar(lista);
void ListarN(lista, int posiciones);
char * BuscarComando(lista, int posicion);

#endif
