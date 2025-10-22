#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <signal.h>

#include "listProc.h"

struct SEN{
    char *nombre;
    int senal;
};

static struct SEN sigstrnum[]={   
	{"HUP", SIGHUP},
	{"INT", SIGINT},
	{"QUIT", SIGQUIT},
	{"ILL", SIGILL}, 
	{"TRAP", SIGTRAP},
	{"ABRT", SIGABRT},
	{"IOT", SIGIOT},
	{"BUS", SIGBUS},
	{"FPE", SIGFPE},
	{"KILL", SIGKILL},
	{"USR1", SIGUSR1},
	{"SEGV", SIGSEGV},
	{"USR2", SIGUSR2}, 
	{"PIPE", SIGPIPE},
	{"ALRM", SIGALRM},
	{"TERM", SIGTERM},
	{"CHLD", SIGCHLD},
	{"CONT", SIGCONT},
	{"STOP", SIGSTOP},
	{"TSTP", SIGTSTP}, 
	{"TTIN", SIGTTIN},
	{"TTOU", SIGTTOU},
	{"URG", SIGURG},
	{"XCPU", SIGXCPU},
	{"XFSZ", SIGXFSZ},
	{"VTALRM", SIGVTALRM},
	{"PROF", SIGPROF},
	{"WINCH", SIGWINCH}, 
	{"IO", SIGIO},
	{"SYS", SIGSYS},
/*senales que no hay en todas partes*/
#ifdef SIGPOLL
	{"POLL", SIGPOLL},
#endif
#ifdef SIGPWR
	{"PWR", SIGPWR},
#endif
#ifdef SIGEMT
	{"EMT", SIGEMT},
#endif
#ifdef SIGINFO
	{"INFO", SIGINFO},
#endif
#ifdef SIGSTKFLT
	{"STKFLT", SIGSTKFLT},
#endif
#ifdef SIGCLD
	{"CLD", SIGCLD},
#endif
#ifdef SIGLOST
	{"LOST", SIGLOST},
#endif
#ifdef SIGCANCEL
	{"CANCEL", SIGCANCEL},
#endif
#ifdef SIGTHAW
	{"THAW", SIGTHAW},
#endif
#ifdef SIGFREEZE
	{"FREEZE", SIGFREEZE},
#endif
#ifdef SIGLWP
	{"LWP", SIGLWP},
#endif
#ifdef SIGWAITING
	{"WAITING", SIGWAITING},
#endif
 	{NULL,-1},
	};    /*fin array sigstrnum */


int ValorSenal(char * sen)  /*devuelve el numero de senial a partir del nombre*/ { 
  int i;
  for (i=0; sigstrnum[i].nombre!=NULL; i++)
  	if (!strcmp(sen, sigstrnum[i].nombre))
		return sigstrnum[i].senal;
  return -1;
}

char *NombreSenal(int sen)  /*devuelve el nombre senal a partir de la senal*/ {			/* para sitios donde no hay sig2str*/
 int i;
  for (i=0; sigstrnum[i].nombre!=NULL; i++)
  	if (sen==sigstrnum[i].senal)
		return sigstrnum[i].nombre;
 return ("SIGUNKNOWN");
}

tipoLista * CrearListaProc(){
    tipoLista * lista;
    lista = (tipoLista *) malloc(sizeof(tipoLista));
    lista->tamaño = 0;
    return lista;
}

void InsertarItemProc(tipoLista ** lista, pid_t pid, char * cmd[]){
    int j=0;
    int aux = (*lista)->tamaño;
    (*lista)->elementos[aux] = (tipoNodo*)malloc(sizeof(tipoNodo));
    (*lista)->elementos[aux]->pid = pid;

    strcpy((*lista)->elementos[aux]->linea, " ");
    while (cmd[j] != NULL){
        strcat((*lista) ->elementos[aux]->linea,cmd[j]);
        strcat((*lista)->elementos[aux]->linea," ");
        j++;
    }

    (*lista)->elementos[aux]->fecha = time(NULL);
    (*lista)->elementos[aux]->status = 0;
    (*lista)->elementos[aux]->state = 0;
    (*lista)->elementos[aux]->eliminado = 0;
    (*lista)->tamaño = aux + 1;

}

int ListaVacia(tipoLista * lista){
    if(lista->tamaño == 0){
        return 1;
    }else return 0;
}

void VaciarProcesos(tipoLista ** lista){
    int aux = (*lista)->tamaño;
    int i = 0;
    for(i = 0; i<aux; i++){
        free((*lista)->elementos[i]);
    }
    (*lista)->tamaño = 0;
}

void EliminarListaProcesos(tipoLista ** lista){
	VaciarProcesos(lista);
	free(*lista);
}

void ListarProcesos(tipoLista ** lista){
	if(ListaVacia(*lista) == 1){
		printf("Lista vacía\n");
	} else{
		int i = 0;
		int vacia = 1;
		pid_t pid;
		int estado;
		int aux = (*lista)->tamaño;
		char fecha [100];
		for(i = 0; i < aux; i++){
			if((*lista)->elementos[i]->eliminado == 0){
				vacia = 0;
				struct tm * tm = localtime(&((*lista)->elementos[i]->fecha));
				strftime(fecha,100, "%c", tm);
				pid = (*lista)->elementos[i]->pid;
				printf(" %d p=%d %s ", pid, getpriority(PRIO_PROCESS,pid),fecha);
				if(waitpid(pid, &estado, WNOHANG |WUNTRACED |WCONTINUED)==pid){
					if(WIFEXITED(estado)){
						printf(" EXITED (%03d) ", WEXITSTATUS(estado));
						(*lista)->elementos[i]->state = 2;
					}else if(WIFSIGNALED(estado)){
						printf(" SIGNALED (%s) ", NombreSenal(WTERMSIG(estado)));
						(*lista)->elementos[i]->state = 3;
					}else if(WIFSTOPPED(estado)){
						printf(" STOPPED (%s) ", NombreSenal(WSTOPSIG(estado)));
						(*lista)->elementos[i]->state = 1;
					}else if(WIFCONTINUED(estado)){
						printf(" RUNNING (000) ");
						(*lista)->elementos[i]->state = 0;
					}
					(*lista)->elementos[i]->status = estado;
				}else{
					switch((*lista)->elementos[i]->state){
						case 0:
							printf(" RUNNING (000)");
							break;
						case 1:
							printf(" STOPPED (%s) ", NombreSenal(WSTOPSIG((*lista)->elementos[i]->status)));
							break;
						case 2:
							printf(" EXITED (%03d) ", WEXITSTATUS((*lista)->elementos[i]->status));
							break;
						case 3:
							printf(" SIGNALED (%s) ", NombreSenal(WTERMSIG((*lista)->elementos[i]->status)));
							break;
					}
				}
				printf("%s\n", (*lista)->elementos[i]->linea);
			}
		}
		if(vacia == 1){
			printf("Lista vacía\n");
		}
	}
}

void EliminarProcesosTerminados(tipoLista ** lista){
	if(ListaVacia(*lista) == 1){
		printf("Lista vacía\n");
	}else{
		int i = 0;
		int estado, vacia = 1;
		int aux = (*lista)->tamaño;
		int pid;
		for(i = 0; i < aux; i++){
			if((*lista)->elementos[i]->eliminado == 0){
				vacia = 0;
				pid = (*lista)->elementos[i]->pid;
				if(waitpid (pid,&estado, WNOHANG |WUNTRACED |WCONTINUED) == pid){
					if(WIFEXITED(estado)){
						(*lista)->elementos[i]->state = 2;
						(*lista)->elementos[i]->status = estado;
						(*lista)->elementos[i]->eliminado = 1;
					}
				}else{
					if((*lista)->elementos[i]->state == 2){
						(*lista)->elementos[i]->eliminado = 1;
					}
				}
			}
		}
		if(vacia == 1){
			printf("Lista vacía\n");
		}
	}
}

void EliminarSenalados(tipoLista ** lista){
    if(ListaVacia(*lista) == 1){
        printf("Empty List\n");
    } else {
        int i = 0;
        int estado;
        int pid, vacia = 1;
        int aux = (*lista)->tamaño;
        for(i = 0; i < aux; i++){
            if((*lista)->elementos[i]->eliminado == 0){
                vacia = 0;
                pid = (*lista)->elementos[i]->pid;
                if (waitpid (pid, &estado, WNOHANG |WUNTRACED |WCONTINUED)==pid){
                    if(WIFSIGNALED(estado)){
                        (*lista)->elementos[i]->state = 3;
                        (*lista)->elementos[i]->status = estado;
                        (*lista)->elementos[i]->eliminado = 1;
                    }
                } else {
                    if((*lista)->elementos[i]->state == 3){
                        (*lista)->elementos[i]->eliminado = 1;
                    }   
                }
            }
        }
        if(vacia == 1){
            printf("Lista vacía\n");
        }
    }       
}

int BuscarListarPid(tipoLista ** lista, int pidBuscado, int esperar){
    if(ListaVacia(*lista)){
        return 0;
    } else {
        int i = 0, estado;
        char fecha[MAXENT];
        for(i = 0; i<(*lista)->tamaño; i++){
            if(((*lista)->elementos[i]->pid == pidBuscado) && ((*lista)->elementos[i]->eliminado == 0)){
                struct tm * tm = localtime(&((*lista)->elementos[i]->fecha));
                strftime(fecha, 100, "%c", tm);
                printf(" %d p=%d %s ", pidBuscado, getpriority(PRIO_PROCESS, pidBuscado), fecha);
                if(esperar == 1){
                    if (waitpid (pidBuscado, &estado, WUNTRACED |WCONTINUED)==pidBuscado){
                        /*the integer estado contains info on the status of process pid*/
                        if(WIFEXITED(estado)){
                            printf(" EXITED (%03d) ", WEXITSTATUS(estado));
                            (*lista)->elementos[i]->state = 2;//EXIT
                        }else if(WIFSIGNALED(estado)){
                            printf(" SIGNALED (%s) ", NombreSenal(WTERMSIG(estado)));
                            (*lista)->elementos[i]->state = 3;//SIGNALED
                        }else if(WIFSTOPPED(estado)){
                            printf(" STOPPED (%s) ", NombreSenal(WSTOPSIG(estado)));
                            (*lista)->elementos[i]->state = 1;//STOPPED
                        }else if(WIFCONTINUED(estado)){
                            printf(" RUNNING (000) ");
                            (*lista)->elementos[i]->state = 0;//RUNNING
                        }
                        (*lista)->elementos[i]->status = estado;
                    } else {
                        /*the integer estado contains NO VALID INFORMATION, process state has not changed since we last checked */
                        switch((*lista)->elementos[i]->state){
                            case 0:
                                printf(" RUNNING (000) ");
                                break;
                            case 1:
                                printf(" STOPPED (%s) ", NombreSenal(WSTOPSIG((*lista)->elementos[i]->status)));
                                break;
                            case 2:
								printf(" EXITED (%03d) ", WEXITSTATUS((*lista)->elementos[i]->status));
								break;
                            case 3:
								printf(" SIGNALED (%s) ", NombreSenal(WTERMSIG((*lista)->elementos[i]->status)));
                                break;
                        }   
                    }
                } else {
                    if (waitpid (pidBuscado, &estado, WNOHANG |WUNTRACED |WCONTINUED) == pidBuscado){
                        /*the integer estado contains info on the status of process pid*/
                        if(WIFEXITED(estado)){
                            printf(" EXITED (%03d) ", WEXITSTATUS(estado));
                            (*lista)->elementos[i]->state = 2;
                        }else if(WIFSIGNALED(estado)){
                            printf(" SIGNALED (%s) ", NombreSenal(WTERMSIG(estado)));
                            (*lista)->elementos[i]->state = 3;
                        }else if(WIFSTOPPED(estado)){
                            printf(" STOPPED (%s) ", NombreSenal(WSTOPSIG(estado)));
                            (*lista)->elementos[i]->state = 1;
                        }else if(WIFCONTINUED(estado)){
                            printf(" RUNNING (000) ");
                            (*lista)->elementos[i]->state = 0;
                        }
                        (*lista)->elementos[i]->status = estado;
                    } else {
                        /*the integer estado contains NO VALID INFORMATION, process state has not changed since we last checked */
                        switch((*lista)->elementos[i]->state){
                            case 0:
                                printf(" RUNNING (000) ");
                                break;
                            case 1:
                                printf(" STOPPED (%s) ", NombreSenal(WSTOPSIG((*lista)->elementos[i]->status)));
                                break;
                            case 2:
								printf(" EXITED (%03d) ", WEXITSTATUS((*lista)->elementos[i]->status));
                                break;
                            case 3:
								printf(" SIGNALED (%s) ", NombreSenal(WTERMSIG((*lista)->elementos[i]->status)));
                                break;
                                
                        }   
                    }
                }
                printf("%s\n", (*lista)->elementos[i]->linea);
                return 1;
            }
        }
        return 0;
    }
}

int BuscarPid(tipoLista * lista, int pidBuscado){
    if(ListaVacia(lista) == 1){
        return 0;
    } else {
        int i;
        for(i=0; i<lista->tamaño; i++){
            if(lista->elementos[i]->pid == pidBuscado){
                return 1;
            }
        }
        return 0;
    }
}

void EliminarPid(tipoLista ** lista, int pidBuscado){
    if(ListaVacia(*lista) == 1){
        return;
    } else {
        int i;
        for(i=0; i<(*lista)->tamaño; i++){
            if((*lista)->elementos[i]->pid == pidBuscado){
                (*lista)->elementos[i]->eliminado = 1;
                return;
            }
        }
        return;
    }
}