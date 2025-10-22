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
#include <fcntl.h>
#include <dirent.h>
#include <pwd.h>
#include <grp.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <sys/shm.h>
#include <sys/time.h>
#include <sys/resource.h>
#include "list.h"
#include "listMem.h"
#include "listProc.h"

#define No_repetir "No_repetir"
#define MAX_DIR 70
#define MAXENT 100
#define MAXTROZOS 20
#define AUTOR1 "Alejandro Camino Pardo"
#define AUTOR2 "Autor2"
#define LOGIN1 "a.camino"
#define LOGIN2 "autor.2"
#define TAMANO 2048
#define MAXVAR 1000

extern char **environ;

//VARIABLES GLOBALES
int variable_global_1 = 0;
int variable_global_2 = 1;
int variable_global_3 = 2;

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

char LetraTF (mode_t m)
{
     switch (m&S_IFMT) { /*and bit a bit con los bits de formato,0170000 */
        case S_IFSOCK: return 's'; /*socket */
        case S_IFLNK: return 'l'; /*symbolic link*/
        case S_IFREG: return '-'; /* fichero normal*/
        case S_IFBLK: return 'b'; /*block device*/
        case S_IFDIR: return 'd'; /*directorio */ 
        case S_IFCHR: return 'c'; /*char device*/
        case S_IFIFO: return 'p'; /*pipe*/
        default: return '?'; /*desconocido, no deberia aparecer*/
     }
}
/*las siguientes funciones devuelven los permisos de un fichero en formato rwx----*/
/*a partir del campo st_mode de la estructura stat */
/*las tres son correctas pero usan distintas estrategias de asignación de memoria*/

char * ConvierteModo (mode_t m, char *permisos){
    strcpy (permisos,"---------- ");
    
    permisos[0]=LetraTF(m);
    if (m&S_IRUSR) permisos[1]='r';    /*propietario*/
    if (m&S_IWUSR) permisos[2]='w';
    if (m&S_IXUSR) permisos[3]='x';
    if (m&S_IRGRP) permisos[4]='r';    /*grupo*/
    if (m&S_IWGRP) permisos[5]='w';
    if (m&S_IXGRP) permisos[6]='x';
    if (m&S_IROTH) permisos[7]='r';    /*resto*/
    if (m&S_IWOTH) permisos[8]='w';
    if (m&S_IXOTH) permisos[9]='x';
    if (m&S_ISUID) permisos[3]='s';    /*setuid, setgid y stickybit*/
    if (m&S_ISGID) permisos[6]='s';
    if (m&S_ISVTX) permisos[9]='t';
    
    return permisos;
}

//Comprobacion de fichero
int isFile(char* nombre){
    DIR* dir = opendir(nombre);
    if(dir != NULL){
        closedir(dir);
        return 0;
    }
    if(errno = ENOTDIR) return 1;

    return -1;
}

//Comando autores
void autores(char * trozos[]){

    if (trozos[1]==NULL) {
        printf("Autores y logins:\n%s\t%s\n%s\t%s\n", AUTOR1,AUTOR2,LOGIN1,LOGIN2);
    } else if (!strcmp(trozos[1],"-l")){
        printf("Logins:\n%s\n%s\n", LOGIN1,LOGIN2);
    } else if (!strcmp(trozos[1], "-n")){
        printf("Nombres:\n%s\n%s\n", AUTOR1,AUTOR2);
    } else return;
}

//Comando pid[-p]
void PID(char * trozos[]){
    if (trozos[1]==NULL){

        printf("%d\n",getpid());
    } else if (!strcmp(trozos[1],"-p")){
       printf("%d\n",getppid());
    }
}

//Comando carpeta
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

//Comando fecha[-d][-h]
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

//Comando historico[-c][-N]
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
    return No_repetir;
}

//Comando comando[-N]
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
    return No_repetir;
}

//Comando infosis
void infosis(char * trozos[]){
    if (trozos[1]==NULL){
        struct utsname NombreEquipo;
        uname(&NombreEquipo);
        printf("%s\n", NombreEquipo.sysname);

    }
}

//Comando ayuda[nombre comando]
void ayuda(char * trozos[]){
    if (trozos[1]==NULL){
        puts("autores, pid, carpeta, fecha, hist, comando, infosis, ayuda, fin, salir, bye, crear, borrar, borrarrec, stat, list");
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
    }else if (!strcmp(trozos[1], "crear")){
        puts("Crear: ");
        puts("Si le pasamos un nombre crea un directorio con ese nombre");
        puts("Si le pasamos el parámetro .f y un nombre crea un fichero con ese nombre");
    }else if(!strcmp(trozos[1], "borrar")){
        puts("Borrar: ");
        puts("Si le pasamos el nombre de un fichero o directorio vacio, los borra");
    }else if(!strcmp(trozos[1], "borrarrec")){
        puts("Borrarrec: ");
        puts("Si le pasamos el nombre de un fichero o directorio no vacio, los borra recursivamente");
    }else if (!strcmp(trozos[1], "list")){
        puts("List: ");
        puts("Si le pasamos [-reca], recursivo(antes)");
        puts("Si le pasamos [-recb], recursivo (despues)");
        puts("Si le pasamos [-hid] incluye en la lista los ficheros ocultos");
        puts("Si le pasamos [-long], muestra listado largo de ficheros ");
        puts("Si le pasamos [-link], si es enlace simbolico, el path contenido");
        puts("Si le pasamos [-acc], muestra el acesstime");
    }else if(!strcmp(trozos[1], "stat")){
        puts("Stat: ");
        puts("Si le pasamos [-long], muestra listado largo de ficheros");
        puts("Si le pasamos [-link] si es emlace simbolico, el path contenido");
        puts("Si le pasamos [-acc], muestra el acesstime");
    }
}

//Comando crear[-f]
void crear(char *trozos[], int tokens){
    if(tokens == 1){
        printf("Faltan argumentos\n");
    }else if (tokens == 2){
        if(trozos[1] != NULL){
            mkdir(trozos[1], 0700);
        }
    }else if(tokens == 3){
        if(!strcmp(trozos[1],"-f")){
            creat(trozos[2], 0700);
        }
    }
}

//Comando borrarrec 
void borrarrec(char * nombre){   
    if (isFile(nombre) == 0){ // directorio
        DIR * dir;
        struct dirent *dirent;
        dir=opendir(nombre);
        while ((dirent=readdir(dir))!=NULL){
            if ((strcmp(dirent->d_name, ".") == 0 || strcmp(dirent->d_name, "..") == 0)){
                continue;
            }
            char * path = malloc(PATH_MAX);
            strcpy(path, nombre);
            strcat(path, "/");
            strcat(path, dirent->d_name);
            borrarrec(path);
            free(path);

            if (rmdir(nombre)!=-1){
            printf("%s borrado correctamente\n", nombre);
            }
            else perror("Error de borrado\n");
            closedir(dir);
            }   
        }else{ // no directorio
            if (remove(nombre)==0){
            printf("%s borrado correctamente\n", nombre);
            }else perror("Error de borrado");
            }
}

//Comando borrar
void borrar(char * trozos[], int aux, int recursivo){                          
    if (recursivo == 1){
        if(aux > 1){
            for(int i = 0; i<aux; i++){
                if(isFile(trozos[i]) == 0){      // Directorio     
                    if(rmdir(trozos[i]) == 0){
                        printf("%s borrado correctamente\n", trozos[i]);
                    }else{
                    perror("No se puede borrar\n");
                    printf("Directorio: %s", trozos[i]);
                    }
                }
                else if(unlink(trozos[i]) == 0){  // File
                    printf("%s borrado correctamente\n", trozos[i]);
                }else perror("\n");
                }
            }else printf("No hay argumentos para borrar\n");
    } // recursivo
    else if(aux == 1){
        char buffer[MAX_DIR];
        printf("%s\n", getcwd(buffer, MAX_DIR));
    }else{
        for (int i = 0; i<aux; i++){
            borrarrec(trozos[i]);
        }
    }
}

//Comando stat[-long][-link][-acc]
void mostrarOpciones(struct stat stats, char file[], bool acc, bool link){
    struct tm dt;
    char permisos[12];
    if(acc) {
        dt = *(gmtime(&stats.st_atim.tv_sec));
        printf("%04d/%02d/%02d-%02d:%02d", dt.tm_year + 1900, dt.tm_mon, dt.tm_mday, dt.tm_hour, dt.tm_min);
        

    }else {
        dt = *(gmtime(&stats.st_mtim.tv_sec));                                      
        printf("%04d/%02d/%02d-%02d:%02d", dt.tm_year + 1900, dt.tm_mon, dt.tm_mday, dt.tm_hour, dt.tm_min);

    }
    printf("%3ld(%ld)  %s %s  %s  %ld", stats.st_nlink, stats.st_ino, getpwuid(stats.st_uid)->pw_name, getgrgid(stats.st_gid)->gr_name, ConvierteModo(stats.st_mode, permisos), stats.st_size);
    printf("\t%s", file);
    if(link) {
        if(S_ISLNK(stats.st_mode)){
            char buff[128];
            stat(file, &stats);
            if(readlink(file, buff, sizeof(buff)-1) != -1){
                printf(" -> %s", buff);
            } else {
                printf("Error: %s", strerror(errno));
            }
        }
    }
    printf("\n");
}

void Stat(char *trozos[], int tokens){
    if(tokens == 1){
        char buffer[MAX_DIR];
        printf("%s\n", getcwd(buffer, MAX_DIR));
        return;
    }else{
        struct stat stats;
        bool acc = false, opt = false, link = false, longop = false;
        int cnt = 0;
        for(int i = 1; i < tokens; i++){
            if(strcmp(trozos[i], "-long") == 0){
                longop = true;
                opt = true;
                cnt++;
            }else if(strcmp(trozos[i], "-acc") == 0){
                acc = true;
                opt = true;
                cnt++;
            }else if(strcmp(trozos[i], "-link") == 0){
                link = true;
                opt = true;
                cnt++;
            }
            if((trozos[i][0] == '-') && ( (strcmp(trozos[i], "-long") != 0) && (strcmp(trozos[i], "-acc") != 0) && (strcmp(trozos[i], "-link") != 0) ) ) {
                printf("Option [%s] not found\n", trozos[i]);
                cnt++;
            }
        }
        if (!opt || ! longop) {
            for(int i = cnt+1; i< tokens; i++) {
                if (lstat(trozos[i], &stats) == 0){
                    printf("\t%ld %s\n",stats.st_size, trozos[i]);
                } else {
                    printf("Cannot access %s: No such file or directory\n", trozos[i]);
                }
            }   
        } else {
            for(int i = cnt+1; i < tokens; i++) {
                if (lstat(trozos[i], &stats) == 0){
                    mostrarOpciones(stats, trozos[i], acc, link);
                } else {
                    printf("Cannot access %s: No such file or directory\n", trozos[i]);
                }
            }
        }
    }
}

//Comando list[-reca][-recb][-hid][-long][-link][-acc]
void recASearch(char *dir_name, bool acc, bool link, bool hid, bool pprop){
    char path[1000];
    struct dirent *dp;
    DIR *dir = opendir(dir_name);
    struct stat stats;

    if (!dir) {
        return;
    }

    strcpy(path, dir_name);
    printf("************%s\n",dir_name);
    while ((dp = readdir(dir)) != NULL) {
        strcpy(path, dir_name);
        strcat(path, "/");
        strcat(path, dp->d_name);
        if (strcmp(dp->d_name, ".") != 0 && strcmp(dp->d_name, "..") != 0) {
            if (hid || dp->d_name[0] != '.') {
            	
                if(pprop) {
                    stat(path, &stats);
                    mostrarOpciones(stats, path, acc, link);
                } else {
                    stat(path , &stats);
                    printf("\t%ld  %s\n",stats.st_size , dp->d_name);
                    
                }
	
                strcpy(path, dir_name);
                strcat(path, "/");
                strcat(path, dp->d_name);
                recASearch(path, acc, link, hid, pprop);
            }
            
        }else{
            stat(path , &stats);
            printf("\t%ld  %s\n",stats.st_size , dp->d_name);
        }
    }

    closedir(dir);
}

void recBSearch(char *dir_name, bool acc, bool link, bool hid, bool pprop) {          //NO TERMINADA
    char path[1000];
    struct dirent *dp;
    DIR *dir = opendir(dir_name);
    struct stat stats;

    if (!dir) {
        return;
    }

    strcpy(path, dir_name);
    printf("************%s\n",dir_name);
    while ((dp = readdir(dir)) != NULL) {
        if (strcmp(dp->d_name, ".") != 0 && strcmp(dp->d_name, "..") != 0) {
            if (hid || dp->d_name[0] != '.') {
                strcpy(path, dir_name);
                strcat(path, "/");
                strcat(path, dp->d_name);
                recBSearch(path, acc, link, hid, pprop);
            }
        }
        if(strcmp(dp -> d_name, ".") != 0 && strcmp(dp ->d_name, "..") != 0  && pprop && !hid){
            stat(path, &stats);
            mostrarOpciones(stats, path, acc, link);
        }else {
            stat(path, &stats);
            printf("\t%ld %s\n",stats.st_size, dp->d_name);
        }
    }
    closedir(dir);
}

void openDir(char *dir_name, bool acc, bool link, bool hid, bool pprop) {
    struct dirent *dp;
    DIR *dir;
    struct stat stats;
    char path [1000];

    dir = opendir(dir_name);
    if(dir == NULL) {
        return;
    }

    strcpy(path, dir_name);
    printf("************%s\n",dir_name);
    while( (dp=readdir(dir)) ) {
        strcpy(path, dir_name);
        strcat(path, "/");
        strcat(path, dp->d_name);

        if (strcmp(dp->d_name, ".") != 0 && strcmp(dp->d_name, "..") != 0) {
            if (hid || dp->d_name[0] != '.') {
                if(pprop) {
                    stat(path, &stats);
                    mostrarOpciones(stats, path, acc, link);
                } else {
                    stat(path, &stats);
                    printf("\t%ld %s\n",stats.st_size ,dp->d_name);
                }
            }
        }
    }

    closedir(dir);
}

void list(char * trozos[], int tokens) {
    struct stat stats;
    bool longOpt = false, acc = false, link = false, hid = false, reca = false, recb = false;
    int linkCnt = 0, hidCnt = 0, accCnt = 0, longCnt = 0, recaCnt = 0, recbCnt = 0; 
    int optCnt = 0;

    if (tokens==1) {
        char buffer[PATH_MAX];
        printf("%s\n", getcwd(buffer, PATH_MAX));
        return;
    }

    for(int i=1; i<tokens; i++) {

        if (strcmp(trozos[i], "-link") == 0) {
            link=true;
            linkCnt++;
            optCnt++;
        }

        if (strcmp(trozos[i], "-hid") == 0) {
            hid=true;
            hidCnt++;
            optCnt++;
        }

        if (strcmp(trozos[i], "-long") == 0) {
            longOpt=true;
            longCnt++;
            optCnt++;
        }

        if (strcmp(trozos[i], "-acc") == 0) {
            acc = true;
            accCnt++;
            optCnt++;
        }

        if (strcmp(trozos[i], "-reca") == 0) {
            reca=true;
            recaCnt++;
            optCnt++;
        }

        if (strcmp(trozos[i], "-recb") == 0) {
            recb=true;
            recbCnt++;
            optCnt++;
        }

        if ((trozos[i][0] =='-') && ( (strcmp(trozos[i], "-long") != 0) && (strcmp(trozos[i], "-acc") != 0) && (strcmp(trozos[i], "-link") != 0) && (strcmp(trozos[i], "-hid") != 0) && (strcmp(trozos[i], "-reca") != 0) && (strcmp(trozos[i], "-recb") != 0) ) ) {
            printf("Option [%s] not found\n", trozos[i]);
            optCnt++;
        }
}

    if ( (linkCnt>1) || (hidCnt>1) || (longCnt>1) || (accCnt>1) || (recaCnt>1) || (recbCnt>1) ) {
        printf("Repited options in command 'list'\n");
        return;
    }

    if( (recaCnt == 1) && (recbCnt == 1) ) {
        printf("Uncompatible command options in command 'list'\n");
        return;
    }

    if (reca) {
        for(int i = optCnt + 1 ; i < tokens; i++) {
            if (lstat(trozos[i], &stats) == 0) {
                if( (S_ISREG(stats.st_mode)) || (S_ISLNK(stats.st_mode)) ){
                    if (longOpt) {
                        mostrarOpciones(stats, trozos[i], acc, link);
                    } else {
                        //mostrarOpciones(stats, trozos[i], acc, link);
                        printf("\t%ld %s\n",stats.st_size, trozos[i]);
                    }
                }
                recASearch(trozos[i], acc, link, hid, longOpt);
            } else {
                printf("Cannot access %s: No such file or directory\n", trozos[i]);
            }
        }
    } else if (recb) {
        for(int i = optCnt +1 ; i <  tokens; i++) {
            if (lstat(trozos[i], &stats) == 0) {
                if( (S_ISREG(stats.st_mode)) || (S_ISLNK(stats.st_mode)) ) {
                    if (longOpt) {
                        mostrarOpciones(stats, trozos[i], acc, link);
                    } else {
                        printf("%s\n", trozos[i]);
                    }
                }
                recBSearch(trozos[i], acc, link, hid, longOpt);
            } else {
                printf("Cannot access %s: No such file or directory\n", trozos[i]);
            }
        }
    } else {
        for(int i = optCnt + 1; i < tokens; i++) {
            if (lstat(trozos[i], &stats) == 0) {
                if (hid || trozos[i][0] != '.') {
                    if (longOpt) {
                        mostrarOpciones(stats, trozos[i], acc, link);
                    } else {
                        printf("%s\n", trozos[i]);
                    }
                }
                openDir(trozos[i], acc, link, hid, longOpt);
            } else {
                printf("Cannot access %s: No such file or directory\n", trozos[i]);
            }
        }
    }
}

//Comando allocate [-malloc] [-shared] [-createshared] [-mmap]
void * ObtenerMemoriaShmget (key_t clave, size_t tam, lista * memoria){
    void * p;
    int aux,id,flags=0777;
    struct shmid_ds s;

    if (tam)     
        flags=flags | IPC_CREAT | IPC_EXCL;
    if (clave==IPC_PRIVATE)  
        {errno=EINVAL; return NULL;}
    if ((id=shmget(clave, tam, flags))==-1)
        return (NULL);
    if ((p=shmat(id,NULL,0))==(void*) -1){
        aux=errno;
        if (tam)
             shmctl(id,IPC_RMID,NULL);
        errno=aux;
        return (NULL);
    }
    shmctl (id,IPC_STAT,&s);
    InsertarItemMem(memoria, p, "nombre", "shared memory", s.shm_segsz,clave);
 
    return (p);
}

void do_AllocateCreateshared (char *tr[], lista * memoria){
   key_t cl;
   size_t tam;
   void *p;

   if (tr[0]==NULL || tr[1]==NULL) {
		ListarMem(*memoria, "shared memory");
		return;
   }
  
   cl=(key_t)  strtoul(tr[0],NULL,10);
   tam=(size_t) strtoul(tr[1],NULL,10);
   if (tam==0) {
	printf ("No se asignan bloques de 0 bytes\n");
	return;
   }
   if ((p=ObtenerMemoriaShmget(cl,tam, memoria))!=NULL)
		printf ("Asignados %lu bytes en %p\n",(unsigned long) tam, p);
   else
		printf ("Imposible asignar memoria compartida clave %lu:%s\n",(unsigned long) cl,strerror(errno));
}

void * MapearFichero (char * fichero, int protection, lista * memoria){
    int df, map=MAP_PRIVATE,modo=O_RDONLY;
    struct stat s;
    void *p;

    if (protection&PROT_WRITE)
          modo=O_RDWR;
    if (stat(fichero,&s)==-1 || (df=open(fichero, modo))==-1)
          return NULL;
    if ((p=mmap (NULL,s.st_size, protection,map,df,0))==MAP_FAILED)
           return NULL;
    InsertarItemMem(memoria,p,fichero,"mmap",s.st_size,0);
    return p;
}

void do_AllocateMmap(char *arg[], lista * memoria){
     char *perm;
     void *p;
     int protection=0;

     if (arg[0]==NULL){
        ListarMem(*memoria, "mmap"); 
        return;
        }
     if ((perm=arg[1])!=NULL && strlen(perm)<4) {
            if (strchr(perm,'r')!=NULL) protection|=PROT_READ;
            if (strchr(perm,'w')!=NULL) protection|=PROT_WRITE;
            if (strchr(perm,'x')!=NULL) protection|=PROT_EXEC;
     }
     if ((p=MapearFichero(arg[0],protection, memoria))==NULL)
             perror ("Imposible mapear fichero");
     else
             printf ("fichero %s mapeado en %p\n", arg[0], p);
}

void do_AllocateShared(char * trozos[], lista * memoria){
    key_t k;
    size_t tam = 0;
    void * p;
    if(trozos[0] == NULL){
        ListarMem(*memoria, "shared memory");
        return;
    }
    k = (key_t) atoi(trozos[0]);
    if((p = ObtenerMemoriaShmget(k,tam,memoria)) == NULL)
        printf("Imposible asignar memoria compartida clave %d: No such file or directory\n" , k);

    else printf("Memoria compartida de clave %d en %p\n" , k, p);
}

void allocate(char *trozos[], int tokens, lista * memoria){

  if(tokens == 1){
    ListarMem(*memoria, NULL);
  }else{
    if(strcmp(trozos[1],"-malloc") == 0){
        if(tokens == 3){
            int size = atoi(trozos[2]);
            if(size > 0){
                void * aux = malloc(size);
                InsertarItemMem(memoria,aux,"nombre", "malloc", size,0);
                printf("Asignados %d at %p\n", size, aux);
            } else{
                printf("No válido\n");
            }
        }else {
            ListarMem(*memoria,"malloc");
        }
        return;
    }else if(strcmp(trozos[1], "-mmap") == 0){
        do_AllocateMmap(trozos + 2, memoria);
        return;
    }else if (strcmp(trozos[1], "-createshared") == 0){
        do_AllocateCreateshared(trozos + 2, memoria);
        return;
    }else if(strcmp(trozos[1], "-shared") == 0){
        do_AllocateShared(trozos + 2, memoria);
        return;
    }else return;
  }
}
  
//Comando deallocate
void do_DeallocateDelkey (char *args[]){
   key_t clave;
   int id;
   char *key=args[2];

   if (key==NULL || (clave=(key_t) strtoul(key,NULL,10))==IPC_PRIVATE){
        printf ("      delkey necesita clave_valida\n");
        return;
   }
   if ((id=shmget(clave,0,0666))==-1){
        perror ("shmget: imposible obtener memoria compartida");
        return;
   }
   if (shmctl(id,IPC_RMID,NULL)==-1)
        perror ("shmctl: imposible eliminar memoria compartida\n");
}

void deallocate(char * trozos[], int tokens, lista * memoria){
    if(tokens == 1){
        ListarMem(*memoria, NULL);
    } else {
        if(strcmp(trozos[1], "-malloc") == 0){
            if(tokens == 3){
                int size = atoi(trozos[2]);
                if(size > 0){
                    eliminarSize(memoria, size, "malloc");
                } else {
                    printf("Inválido");
                }
            } else {
                ListarMem(*memoria, "malloc");
            }
            return;
        } else if (strcmp(trozos[1],"-mmap") == 0){
            if(tokens == 2){
                ListarMem(*memoria, "mmap");
            } else if ( tokens == 3){
                eliminarNombre(memoria, trozos[2], "mmap");
            }
            return;
        } else if (strcmp(trozos[1], "-shared") == 0){
            if(tokens == 2){
                ListarMem(*memoria, "shared memory");
            } else if ( tokens == 3){
                eliminarClave(memoria, atoi(trozos[2]), "shared memory");
            }
            return;
        } else if(strcmp(trozos[1], "-delkey") == 0){
            do_DeallocateDelkey(trozos);
        }else {
            eliminarDireccion(memoria,trozos[1]);
        }
    }
}

//Comando memdump
void memdump(char * trozos[], int tokens){
    if(tokens > 1){
        int cont = 25;
        int aux;
        int i = 0;
        int j = 0;
        void * dir = (void *) strtoul(trozos[1], NULL, 16);
        if(tokens == 3){
            cont = atoi(trozos[2]);
        }
        char * primeraLinea = (char *) dir;
        unsigned int segundaLinea;
        printf("Volcando...");
        while(i < cont){
            for(aux = 0; (j<cont) && (aux<25);i++, aux++){
                if(isprint(primeraLinea[i])){
                    printf("%3c", primeraLinea[i]);
                }else{
                    printf(" ");
                }
            }
            printf("\n");
            for(aux = 0; (j<cont)&&(aux<25); j++, aux++){
                segundaLinea = *((unsigned char * ) &primeraLinea[j]);
                printf(" %2x", segundaLinea);
            }
            printf("\n");
        }
    }
}

//Comando memfill
void LlenarMemoria (void *p, size_t cont, unsigned char byte){
  unsigned char *arr=(unsigned char *) p;
  size_t i;

  for (i=0; i<cont;i++)
		arr[i]=byte;
}

void memfill(char * trozos[], int tokens){
    	if(tokens>1){
		int cont=25;
		int byte=0;
		void * dir = (void *) strtoul(trozos[1], NULL, 16);
		char * Chardir = (char *) dir;
		printf("LLenando ");
		if(tokens == 2){
			printf("128 bytes de memoria con el byte A(41) a partir de la dirección %3p\n",Chardir );
			LlenarMemoria(&dir,128,41);
		}else if(tokens == 3){
			cont = atoi(trozos[2]);
			printf("%d bytes de memoria con el byte A(41) a partir de la dirección %3p\n",cont,Chardir );
			LlenarMemoria(&dir,cont,41);
		}else if(tokens == 4){
			cont = atoi(trozos[2]);
			byte = atoi(trozos[3]);
			printf("%d bytes de memoria con el byte (%02x) a partir de la dirección %3p\n",cont,byte,Chardir );
			LlenarMemoria(&dir,cont,byte);
		}
	}
}

//Comando recurse
void Recursiva (int n){
  char automatico[TAMANO];
  static char estatico[TAMANO];

  printf ("parametro:%3d(%p) array %p, arr estatico %p\n",n,&n,automatico, estatico);

  if (n>0)
    Recursiva(n-1);
}

void recurse(char * trozos[], int tokens){
    if(tokens == 2){
        Recursiva(atoi(trozos[1]));
    }
}

//Comando memory[-blocks|-funcs|-vars|-all|-pmap]
void Do_pmap (void) /*sin argumentos*/{ 
   pid_t pid;       /*hace el pmap (o equivalente) del proceso actual*/
   char elpid[32];
   char *argv[4]={"pmap",elpid,NULL};
   
   sprintf (elpid,"%d", (int) getpid());
   if ((pid=fork())==-1){
      perror ("Imposible crear proceso");
      return;
      }
   if (pid==0){
      if (execvp(argv[0],argv)==-1)
         perror("cannot execute pmap (linux, solaris)");
         
      argv[0]="procstat"; argv[1]="vm"; argv[2]=elpid; argv[3]=NULL;   
      if (execvp(argv[0],argv)==-1)/*No hay pmap, probamos procstat FreeBSD */
         perror("cannot execute procstat (FreeBSD)");
         
      argv[0]="procmap",argv[1]=elpid;argv[2]=NULL;    
            if (execvp(argv[0],argv)==-1)  /*probamos procmap OpenBSD*/
         perror("cannot execute procmap (OpenBSD)");
         
      argv[0]="vmmap"; argv[1]="-interleave"; argv[2]=elpid;argv[3]=NULL;
      if (execvp(argv[0],argv)==-1) /*probamos vmmap Mac-OS*/
         perror("cannot execute vmmap (Mac-OS)");      
      exit(1);
  }
  waitpid (pid,NULL,0);
}

void mostrarMemoria(int control){
    int a = 0;
    int b = 1;
    int c = 2;
    static int x=0, y=1, z=2;

    if(control == 1){
        printf("Funciones programa\t %p\t%p\t%p\n", PID, autores,crear);
        printf("Funciones libreria\t %p\t%p\t%p\n ", strcpy,stat,printf);
    }

    if(control == 2){
        printf("Variables locales \t%p\t%p\t%p\n", &a,&b,&c);
        printf("Variables globales \t%p\t%p\t%p\n", &variable_global_1, &variable_global_2, &variable_global_3);
        printf("Variables estáticas \t%p\t%p\t%p\n", &x,&y,&z);
    }

    if(control == 3){
        printf("Variables locales \t%p\t%p\t%p\n", &a,&b,&c);
        printf("Variables globales \t%p\t%p\t%p\n", &variable_global_1, &variable_global_2, &variable_global_3);
        printf("Variables estáticas \t%p\t%p\t%p\n", &x,&y,&z);
        printf("Funciones programa\t %p\t%p\t%p\n", PID, autores,crear);
        printf("Funciones libreria\t %p\t%p\t%p\n ", strcpy,stat,printf);
    }


}

void memory(char * trozos[], int tokens, lista * memoria){
    if(tokens == 1){
        ListarMem(*memoria, NULL);
    }else{
        if (strcmp(trozos[1], "-funcs") == 0){
            mostrarMemoria(1);
        }else if(strcmp(trozos[1],"-vars") == 0){
            mostrarMemoria(2);
        }else if(strcmp(trozos[1],"-all") == 0){
            mostrarMemoria(3);
            printf("******Lista de bloques asignados para el proceso %d\n", getpid());
            ListarMem(*memoria, NULL);
        }else if(strcmp(trozos[1],"-pmap") == 0){
            Do_pmap();
        }else if(strcmp(trozos[1], "-blocks") == 0){
            printf("******Lista de bloques asignados para el proceso %d\n", getpid());
            ListarMem(*memoria, NULL);
        }else return;
    }
}

//Comando i-o
ssize_t LeerFichero (char *f, void *p, size_t cont){
   struct stat s;
   ssize_t  n;  
   int df,aux;

   if (stat (f,&s)==-1 || (df=open(f,O_RDONLY))==-1)
	return -1;     
   if (cont==-1)   /* si pasamos -1 como bytes a leer lo leemos entero*/
	cont=s.st_size;
   if ((n=read(df,p,cont))==-1){
	aux=errno;
	close(df);
	errno=aux;
	return -1;
   }
   close (df);
   return n;
}

void *  cadtop (char * c){
    void *p;
    sscanf(c, "%p", &p );
    return p;
}

void do_I_O_read (char *ar[]){
   void *p;
   size_t cont=-1;
   ssize_t n;
   if (ar[2]==NULL || ar[3]==NULL){
	printf ("faltan parametros\n");
	return;
   }
   p = cadtop(ar[3]);  /*convertimos de cadena a puntero*/
   if (ar[4]!=NULL)
	cont=(size_t) atoll(ar[4]);

   if ((n=LeerFichero(ar[2],p,cont))==-1)
	perror ("Imposible leer fichero");
   else
	printf ("leidos %lld bytes de %s en %p\n",(long long) n,ar[2],p);
}

ssize_t EscribirFichero (char *f, void *p, size_t cont,int overwrite){
   ssize_t  n;
   int df,aux, flags=O_CREAT | O_EXCL | O_WRONLY;

   if (overwrite)
	flags=O_CREAT | O_WRONLY | O_TRUNC;

   if ((df=open(f,flags,0777))==-1)
	return -1;

   if ((n=write(df,p,cont))==-1){
	aux=errno;
	close(df);
	errno=aux;
	return -1;
   }
   close (df);
   return n;
}

void writeMem(char * trozos[], int tokens){
    if(tokens == 5){
        void * dir = (void *) strtoul(trozos[3],NULL,16);
        int cont = atoi(trozos[4]);
        if(access(trozos[2], F_OK) == 0){
            printf("Imposible escribir %s: File already exists\n", trozos[1]);
        } else {
            crear(trozos,3);
            EscribirFichero(trozos[2],dir,cont,0);
            printf("escritos %d bytes \n", cont);
        }
    } else if(tokens == 6){
        if(strcmp(trozos[2], "-o") == 0){
            creat(trozos[3], 0700);
            void * dir = (void * ) strtoul(trozos[4],NULL,16);
            int cont = atoi(trozos[5]);
            EscribirFichero(trozos[3],dir,cont,1);
            printf("escritos %d bytes \n", cont);

        }else{
            printf("No sirven los argumentos\n");
        }
    } else{
        printf("No hay suficientes argumentos\n");
    }
}

void i_o(char * trozos[], int tokens){
    if(tokens == 1){
        printf("uso: e-s [read|write] ......\n");
    }else{
        if(strcmp(trozos[1],"read")== 0){
            do_I_O_read(trozos);
        }else if (strcmp(trozos[1],"write") == 0){
            writeMem(trozos,tokens);
        }else return;
    }

}

//Comando priority [pìd] [valor]

void priority(char * trozos[],int tokens){
     int pid;
     int valor;
     if(tokens == 1){
        printf("Prioridad del proceso %d es %d\n",getpid(),getpriority(PRIO_PROCESS,0));
     }else if(tokens == 2){
     	pid= atoi(trozos[1]);
        printf("Prioridad del proceso %d es %d\n",pid,getpriority(PRIO_PROCESS,pid));
     }else if(tokens == 3){
     	pid= atoi(trozos[1]);
     	valor= atoi(trozos[2]);
     	if(valor>19){
     	   valor=19;	
     	}
     	if(setpriority(PRIO_PROCESS,pid,valor)==-1){
     	   printf("imposible cambiar la prioridad del proceso %d",pid); 	   
     	}
     }else return;	
}

//Comando showvar var

int BuscarVariable (char * var, char *e[])  /*busca una variable en el entorno que se le pasa como parámetro*/
{
  int pos=0;
  char aux[MAXVAR];
  
  strcpy (aux,var);
  strcat (aux,"=");
  
  while (e[pos]!=NULL)
    if (!strncmp(e[pos],aux,strlen(aux)))
      return (pos);
    else 
      pos++;
  errno=ENOENT;   /*no hay tal variable*/
  return(-1);
}

void showvar(char * trozos[], char **environ, int tokens){
	int i=0,posicion=0;
	if(tokens==1){
	   while(environ[i]!=NULL){
	   	printf("%p->main arg3[%d]=(%p) %s\n",&environ[i],i,environ[i],environ[i]);
	   	i++;
	   }	
	}else if(tokens==2){
	   if((posicion = BuscarVariable(trozos[1],environ)) != -1){
	     printf("Con arg3 main %s(%p) %p\n",environ[posicion],environ[posicion],&environ[posicion]);
	     printf("  Con environ %s(%p) %p\n",environ[posicion],environ[posicion],&environ[posicion]);
	     printf("   Con getenv %s(%p)\n",getenv(trozos[1]),getenv(trozos[1]));
	   }
	} 
}

//Comando changevar [-a|-e|-p] var valor

int CambiarVariable(char * var, char * valor, char *e[]) /*cambia una variable en el entorno que se le pasa como parámetro*/{
                                                            /*lo hace directamente, no usa putenv*/
  int pos;
  char *aux;
   
  if ((pos=BuscarVariable(var,e))==-1)
    return(-1);
 
  if ((aux=(char *)malloc(strlen(var)+strlen(valor)+2))==NULL)
	return -1;
  strcpy(aux,var);
  strcat(aux,"=");
  strcat(aux,valor);
  e[pos]=aux;
  return (pos);
}

void changevar(char * trozos[], char **environ, int tokens){
   static char variable[1024];
   int tamano;
   if(tokens == 4){
      if(strcmp(trozos[1],"-a") ==0 || strcmp(trozos[1],"-e")==0 ){
      	CambiarVariable(trozos[2],trozos[3],environ);
      }else if(strcmp(trozos[1],"-p")==0){
      	tamano=snprintf(variable,sizeof(variable),"%s=%s",trozos[2],trozos[3]);
      	if(tamano<0){
      	   return;
      	}
      	putenv(variable);
      }
   }else{
       puts("Uso: changevar [-a|-e|-p] var valor");
   }
}

//Comando showenv [-environ|-addr]

void showenv(char * trozos[], int tokens,char **environ){
    int i = 0; 
    int posicion = 0;
    if(tokens == 1){
        while(environ[i] != NULL){
            printf("%p->main arg3[%d] = (%p) %s\n", &environ[i], i, environ[i],environ[i]);
            i++;
        }
    }else if(tokens > 1){
        if(strcmp(trozos[1], "-addr") == 0){
            printf("environ:   %p (almacenado en %p)\n", &environ[0], &environ);
            printf("main arg3: %p (almacenado en %p)\n", &environ[0], *environ);
            return;
        }

        while(environ[posicion]!= NULL){
            if(strcmp(trozos[1], "-environ") == 0){
            printf("%p->environ[%d]=(%p) %s\n", &environ[posicion],posicion,environ[posicion],environ[posicion]);
            posicion++;
        }
    }
        
    }
}

//Comando fork

void Cmd_fork (char *tr[], tipoLista * procesos){

	pid_t pid;
	
	if ((pid=fork())==0){
        VaciarProcesos(&procesos);
/*		VaciarListaProcesos(&LP); Depende de la implementación de cada uno*/
		printf ("ejecutando proceso %d\n", getpid());
	}
	else if (pid!=-1)
		waitpid (pid,NULL,0);
}

//Comando execute prog args
/*para sistemas donde no hay (o no queremos usuar) execvpe*/
/*char * Ejecutable (char *s){
	char path[MAXENT];
	static char aux2[MAXENT];
	struct stat st;
	char *p;
	if (s==NULL || (p=getenv("PATH"))==NULL)
		return s;
	if (s[0]=='/' || !strncmp (s,"./",2) || !strncmp (s,"../",3))
        return s;       
	strncpy (path, p, MAXENT);
	for (p=strtok(path,":"); p!=NULL; p=strtok(NULL,":")){
       sprintf (aux2,"%s/%s",p,s);
	   if (lstat(aux2,&st)!=-1)
		return aux2;
	}
	return s;
}*/

/*nt OurExecvpe(const char *file, char *const argv[], char *const envp[]){
   return (execve(Ejecutable(file),argv, envp));
}*/

void execute(char * trozos[], int tokens){
    char prioridad[MAXENT];
    char *aux = prioridad + 1;
    strcpy(prioridad,trozos[tokens-1]);
    if(prioridad[0] == '@'){
        errno = 0;
        trozos[tokens-1] = (char *) NULL;
        if(setpriority(PRIO_PROCESS, getpid(),atoi(aux)) == -1){
            if(errno != 0){
                perror("No se puede cambiar la prioridad\n");
                return;
            }else{
                printf("Prioridad del proceso %d cambiada a %d\n", getpid(), atoi(aux));
            }
        }else{
            printf("Prioridad del proceso %d cambiada a %d\n", getpid(), atoi(aux));
        }
    }
    trozos = trozos + 1;
    execvp(trozos[0],trozos);
    perror(strerror(errno));
        
}


//Añadir procesos en segundo plano
void back(char * trozos[], int tokens, tipoLista * procesos){
    pid_t pid = 0;
    if(tokens == 1){
        printf("Faltan argumentos\n");
    }else if(tokens > 1){
        if((pid = fork()) == 0){
            execute(trozos,tokens);
        }

        InsertarItemProc(&procesos,pid,trozos);
    }
}
        
        
//Comando listjobs

void listjobs(char * trozos[], int tokens, tipoLista * procesos){
    ListarProcesos(&procesos);
    return;
}

//Comando deljobs [-term] [-sig]

void deljobs(char * trozos[], int tokens, tipoLista * procesos){
    if((tokens > 1) && (trozos[1] != NULL)){
        if(strcmp(trozos[1], "-term") == 0){
            EliminarProcesosTerminados(&procesos);
        }else if(strcmp(trozos[1],"-sig") == 0){
            EliminarSenalados(&procesos);
        }else{
            printf("ERROR\n");
        }
    } else {
        printf("No hay argumentos\n");
    }
}

//Comando job [-fg] pid

void job(char * trozos[], int tokens, tipoLista  * procesos){
    if(tokens == 1){
        ListarProcesos(&procesos);
    }else if((tokens == 2) && (strcmp(trozos[1], "-fg") == 0)){
        ListarProcesos(&procesos);
    }else if ( tokens == 2){
        int pid = atoi(trozos[1]);
        if(pid > 0){
            if(BuscarPid(procesos, pid) == 0){
                ListarProcesos(&procesos);
            }else{
                if(BuscarListarPid(&procesos,pid,1) == 1){
                    EliminarPid(&procesos,pid);
                }
            }
        }
    }
}
/*
void Fondo(char * trozos[], int tokens, tipoLista  * procesos){
    pid_t pid = 0;
    char segundoplano[MAXENT];
    //char *aux = segundoplano + 1;
    
    strcpy(segundoplano,trozos[tokens-1]);
    if(segundoplano[0] == '&'){
    	if((pid = fork()) == 0){
            execute(segundoplano,tokens-1);
        }
    	InsertarItemProc(&procesos, pid, trozos);
    }else{
    	return;
    }
}*/

//Procesamiento de la entrada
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
        }else if(!strcmp(trozos[0], "crear")){
            return 9;
        }else if(!strcmp(trozos[0], "borrar")){
            return 10;
        }else if(!strcmp(trozos[0], "borrarrec")){
            return 11;
        }else if(!strcmp(trozos[0], "stat")){
            return 12;
        }else if(!strcmp(trozos[0], "list")){
            return 13;
        }else if(!strcmp(trozos[0],"memdump")){
            return 14;	
        }else if(!strcmp(trozos[0], "memfill")){
            return 15;
        }else if(!strcmp(trozos[0], "recurse")){
            return 16;
        }else if(!strcmp(trozos[0], "memory")){
            return 17;
        }else if(!strcmp(trozos[0], "allocate")){
            return 18;
        }else if(!strcmp(trozos[0], "deallocate")){
            return 19;
        }else if(!strcmp(trozos[0],"i-o")){
            return 20;
        }else if(!strcmp(trozos[0],"priority")){
            return 21;	
        }else if(!strcmp(trozos[0],"showvar")){
            return 22;	
        }else if(!strcmp(trozos[0],"changevar")){
            return 23;	
        }else if(!strcmp(trozos[0], "listjobs")){
            return 24;
        }else if(!strcmp(trozos[0], "showenv")){
            return 25;
        }else if(!strcmp(trozos[0], "job")){
            return 26;
        }else if(!strcmp(trozos[0],"fork")){
            return 27;
        }else if(!strcmp(trozos[0],"execute")){
            return 28;
        }else if(!strcmp(trozos[0], "back")){
            return 29;
        }else if(!strcmp(trozos[0],"deljobs")){
            return 30;
        }
    }
    return 0;
}

//Ejecucion del programa
int main() {	
    lista historico = CrearLista();
    lista Listamemoria = CrearListaMem();
    tipoLista * ListaProcesos = CrearListaProc();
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
            control++;}
        numtokens = TrocearCadena(cadena,trozos);
        if(numtokens > 0){
            if((strcmp("fin", cadena)==0||(strcmp("salir", cadena)==0||(strcmp("bye", cadena)==0)))){
                running_shell = 1;
                EliminarLista(&historico);
                EliminarLista(&Listamemoria);
                EliminarListaProcesos(&ListaProcesos);
                }
                else{
                switch (procesarEntrada(&trozos[0])){
                    case 0:
                    	//Fondo(trozos, numtokens, ListaProcesos);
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
                    case 9:
                        crear(trozos,numtokens);
                        break;
                    case 10:
                        borrar(trozos,numtokens,1);
                        break;
                    case 11:
                        borrar(trozos,numtokens,2);
                        break;
                    case 12:
                        Stat(trozos,numtokens);
                        break;
                    case 13:
                        list(trozos, numtokens);
                        break;
                    case 14:
                        memdump(trozos,numtokens);
                        break;
                    case 15:
                        memfill(trozos,numtokens);
                        break;
                    case 16:
                        recurse(trozos,numtokens);
                        break;
                    case 17:
                        memory(trozos,numtokens,&Listamemoria);
                        break;
                    case 18:
                        allocate(trozos,numtokens,&Listamemoria);
                        break;
                    case 19:
                        deallocate(trozos,numtokens,&Listamemoria);
                        break;
                    case 20:
                        i_o(trozos,numtokens);
                        break;
                    case 21:
                    	priority(trozos,numtokens);
                    	break;
                    case 22:
                    	showvar(trozos,environ,numtokens);
                    	break;
                    case 23:
                    	changevar(trozos,environ,numtokens);
                    	break;
                    case 24:
                        listjobs(trozos,numtokens,ListaProcesos);
                        break;
                    case 25:
                        showenv(trozos,numtokens,environ);
                        break;
                    case 26:
                        job(trozos,numtokens,ListaProcesos);
                        break;
                    case 27:
                        Cmd_fork(trozos,ListaProcesos);
                        break;
                    case 28:
                        execute(trozos,numtokens);
                        break;
                    case 29:
                        back(trozos,numtokens,ListaProcesos);
                        break;
                    case 30:
                        deljobs(trozos,numtokens,ListaProcesos);
                        break;
                    default :
                        break;
                        }
                if(repetir == 0){
                    InsertarItem(&historico, copiapeticion);}
            }
        }
    }
    return 0;
}
