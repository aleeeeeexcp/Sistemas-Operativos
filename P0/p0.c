#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <ctype.h>
#include <errno.h>
#include <sys/utsname.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "list.h"

#define No_repetir "No_repetir"
#define MAXENT 100
#define MAXTROZOS 20
#define PATH_MAX 50
#define AUTOR1 "Alejandro Camino Pardo"
#define AUTOR2 "Alvaro Muñiz Caamaño"
#define LOGIN1 "a.camino"
#define LOGIN2 "alvaro.muniz.caamano"

void imprimirPrompt(){
    printf("->");
}
void leerEntrada(char * cadena, char ** historic, int * nc){
    fgets(cadena,MAXENT,stdin);
    strncpy(historic[*nc],cadena,(size_t)MAXENT);
    (*nc)++;
}
int TrocearCadena(char * cadena, char * trozos[]){
    int i=1;
    if ((trozos[0]=strtok(cadena," \n\t"))==NULL)
        return 0;
    while ((trozos[i]=strtok(NULL," \n\t"))!=NULL)
        i++;
    return i;
}
void autores(char * trozos[]){

    if (trozos[1]==NULL) {
        printf("Autores y logins:\n%s\t%s\n%s\t%s\n", AUTOR1,AUTOR2,LOGIN1,LOGIN2);
    } else if (!strcmp(trozos[1],"-l")){
        printf("Logins:\n%s\n%s\n", LOGIN1,LOGIN2);
    } else if (!strcmp(trozos[1], "-n")){
        printf("Nombres:\n%s\n%s\n", AUTOR1,AUTOR2);
    } else return;
}
void PID(char * trozos[]){
    if (trozos[1]==NULL){

        printf("%d\n",getpid());
    } else if (!strcmp(trozos[1],"-p")){
       printf("%d\n",getppid());
    }
}
void carpeta(char * trozos[]){
    char cwd[PATH_MAX];
    if (trozos[1]==NULL){
        printf("%s\n",getcwd(cwd,sizeof (cwd)));
    } else{
        if(chdir(trozos[1]) != 0){
            perror("No cambio de directorio");
        }else{
            printf("%s\n",getcwd(cwd,sizeof(cwd)));
        }
    }
}
void fecha(char * trozos[]){
    char fecha[50];
    char hora[50];
    char *formatoF = "%d-%m-%Y";
    char *formatoH = "%H:%M:%S";
    time_t t = time(NULL);
    struct tm tiempo = *localtime(&t);
    if (trozos[1]==NULL){
        strftime(fecha, sizeof fecha, formatoF, &tiempo);
        strftime(hora, sizeof hora, formatoH, &tiempo);
        printf("La fecha actual es: %s\n",fecha);
        printf("La hora actual es: %s\n", hora);
    }else if (!strcmp(trozos[1],"-d")){
        strftime(fecha, sizeof fecha, formatoF, &tiempo);
        printf("La fecha actual es: %s\n",fecha);
    } else if (!strcmp(trozos[1],"-h")){
        strftime(hora, sizeof hora, formatoH, &tiempo);
        printf("La hora actual es: %s\n", hora);
    }
}
char * hist(char * trozos[], lista *historico, int num){
    int aux = 0;
    char aux1[MAXTROZOS];
    if(num == 1){
        Listar(*historico);
        return No_repetir;
    }else if(strcmp(trozos[1], "-c") == 0){
        EliminarLista(historico);
        printf("Se ha eliminado el historial\n");
        return No_repetir;
    }else if(trozos[1] != NULL){
        strcpy(aux1,trozos[1]);
        if(aux1[0] == '-'){
            if(isdigit(aux1[1]) != 0){
                aux = atoi(&aux1[1]);
                ListarN(*historico,aux);
                return No_repetir;
            }
        }
        else {
            printf("No valido\n");
            return No_repetir;
        }
        return No_repetir;

    }
}
char * comando(char * trozos[], lista *historico){
    int aux = 0;
    char aux1[MAXTROZOS];
    if(trozos[1] != NULL){
        strcpy(aux1,trozos[1]);
        if(isdigit(aux1[0]) != 0){
            aux = atoi(&aux1[0]);
            printf("%d\n",aux);
            return BuscarComando(*historico, aux);
        }
    } else{
        return No_repetir;
    }
}
void infosis(char * trozos[]){
    if (trozos[1]==NULL){
        struct utsname NombreEquipo;
        uname(&NombreEquipo);
        printf("%s\n", NombreEquipo.sysname);

    }
}
void ayuda(char * trozos[]){
    if (trozos[1]==NULL){
        puts("autores, pid, carpeta, fecha, hist, comando, infosis, ayuda, fin, salir, bye");
    }else if (!strcmp(trozos[1],"autores")){
        puts("Autores: ");
        puts("Si no le pasamos ningun parametro devuelve el nombre y el login de los autores");
        puts("Parametro -l: Devuele solo el login de los autores");
        puts("Parametro -n: Devuelve solo el nombre de los autores");
    }else if (!strcmp(trozos[1],"pid")){
        puts("PID: ");
        puts("Si no le pasamos ningun parametro devuelve el pid de los procesos que ejecutan la shell");
        puts("Parametro -p: Devuelve el pid de los procesos padres del shell");
    }else if (!strcmp(trozos[1],"carpeta")){
        puts("Carpeta: ");
        puts("Si no le pasamos ningun parametro, devuelve el directorio actual");
        puts("Si le pasamos una direccion, el directorio actual pasa a ser el que le indicamos");
    }else if (!strcmp(trozos[1],"fecha")){
        puts("Fecha:");
        puts("Si no le pasamos ningun parametro, devuelve la fecha y el tiempo actual");
        puts("Parametro -d: Devuelve la fecha actual");
        puts("Parametro -h: Devuelve el tiempo actual");

    }else if (!strcmp(trozos[1],"hist")){
        puts("Hist: ");
        puts("Si no le pasamos ningun parametro, devuelve toda la lista de comandos usados");
        puts("Parametro -c: Vacia la lista de comandos");
        puts("Parametro -N: Devuelve el N comando");
    } else if (!strcmp(trozos[1],"comando")){
        puts("Comando: ");
        puts("Realiza el comando N de la lista del hist");
    } else if (!strcmp(trozos[1],"infosis")){
        puts("Infosis: ");
        puts("Devuelve la informacion de la maquina que ejecuta el shell");
    } else if (!strcmp(trozos[1],"ayuda")){
        puts("Ayuda: ");
        puts("Si no le pasamos ningun parametro, devuelve un listado de los comandos del shell");
        puts("Si le pasamos un nombre de comando, devuelve una pequena informacion sobre ese comando");
    } else if (!strcmp(trozos[1],"fin")){
        puts("Fin: ");
        puts("Finaliza el shell");
    } else if (!strcmp(trozos[1],"salir")){
        puts("Salir: ");
        puts("Finaliza el shell");
    } else if (!strcmp(trozos[1],"bye")){
        puts("Bye: ");
        puts("Finaliza el shell");
    }
}
int procesarEntrada(char * trozos[]){
    if(trozos[0]!=NULL){

        if (!strcmp(trozos[0],"autores")){
            return 1;
        } else if(!strcmp(trozos[0],"pid")){
            return 2;
        } else if (!strcmp(trozos[0],"carpeta")){
            return 3;
        }else if (!strcmp(trozos[0],"fecha")){
            return 4;
        }else if (!strcmp(trozos[0],"ayuda")){
            return 5;
        }else if (!strcmp(trozos[0],"comando")){
            return 6;
        }else if (!strcmp(trozos[0],"infosis")){
            return 7;
        }else if (!strcmp(trozos[0],"hist")){
            return 8;
        }else return 0;
    }
}
int main() {
    lista historico = CrearLista();
    char cadena[MAXENT];
    char input[MAXENT];
    char repetirinput[MAXENT];
    char copiapeticion[MAXENT];
    char  *trozos[MAXTROZOS];
    char * historic[4096];
    int running_shell = 0;
    int repetir = 0;
    int control;
    int numtokens = 0;
    printf("¡Bienvenido!\n");
    printf("Introduzca el comando deseado: \n");
    for (int i = 0; i < 4096; ++i){
        historic[i] = malloc((size_t)MAXENT);
    }
    int num_com = 0;
    while (!running_shell){
        imprimirPrompt();
        if((repetir == 0) || (control > 0)){
            leerEntrada(cadena, historic, &num_com);
            strcpy(copiapeticion, cadena);
            control = 0;
        }else{
            strcpy(cadena,repetirinput);
            strcpy(cadena,input);
            control++;
        }
        numtokens = TrocearCadena(cadena,trozos);
        if(numtokens > 0){
            if((strcmp("fin", cadena)==0||(strcmp("salir", cadena)==0||(strcmp("bye", cadena)==0)))){
                running_shell = 1;
                EliminarLista(&historico);
            }else{
                switch (procesarEntrada(&trozos[0]))
                {
                    case 0:
                        printf("Comando no valido\n");
                        break;
                    case 1:
                        autores(trozos);
                        break;
                    case 2:
                        PID(trozos);
                        break;
                    case 3:
                        carpeta(trozos);
                        break;
                    case 4:
                        fecha(trozos);
                        break;
                    case 5:
                        ayuda(trozos);
                        break;
                    case 6:
                        strcpy(input,comando(trozos,&historico));
                        if(strcmp(input,No_repetir) != 0){
                            repetir = 1;
                            break;
                        }
                        repetir = 0;
                        break;
                    case 7:
                        infosis(trozos);
                        break;
                    case 8:
                        strcpy(repetirinput, hist(trozos,&historico, numtokens));
                        if(strcmp(repetirinput,No_repetir) != 0){
                            repetir = 1;
                            break;
                        }
                        repetir = 0;
                        break;
                    default :
                 
                    	break;
                    
                }
                if(repetir == 0){
                    InsertarItem(&historico, copiapeticion);
                }
            }
        }
    }
    return 0;
}