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
#include "list.h"


#define No_repetir "No_repetir"
#define MAX_DIR 70
#define MAXENT 100
#define MAXTROZOS 20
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

char * ConvierteModo (mode_t m, char *permisos)
{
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
void crear(char *trozos[]){
    if(!strcmp(trozos[1], "-f")){
        creat(trozos[2], 0700);
    }else if(trozos[1] != NULL){
        mkdir(trozos[1], 0700);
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


void recASearch(char *dir_name, bool acc, bool link, bool hid, bool pprop) {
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
        }
    
}
return 0;
}

//Ejecucion del programa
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
                    case 9:
                        crear(trozos);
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
