#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

// Función para mostrar errores y terminar el programa
void error(char *msg) {
    perror(msg);
    exit(-1);
}

// Función para leer números desde un archivo
int leerNumeros(char *filename, int **vec) {
    int c, numero, totalNumeros;
    FILE *infile;
    
    infile = fopen(filename, "r");
    if (!infile) {
        error("Error fopen");
    }
    
    // Leer el número total de enteros
    fscanf(infile, "%d", &totalNumeros);
    
    // Asignar memoria para el vector
    *vec = (int *)calloc(totalNumeros, sizeof(int));
    if (!*vec) {
        error("Error calloc");
    }
    
    // Leer los números y almacenarlos en el vector
    for (c = 0; c < totalNumeros; c++) {
        fscanf(infile, "%d", &numero);
        (*vec)[c] = numero;
        printf("Leído: %d\n", numero);
    }
    
    fclose(infile);
    return totalNumeros;
}

// Función para leer el total del archivo de resultados
int leerTotal() {
    FILE *infile;
    int sumap1 = 0, sumap2 = 0, total = 0;
    
    infile = fopen("out.txt", "r");
    if (!infile) {
        error("Error padre archivo resultados");
    }
    
    fscanf(infile, "%d", &sumap1);
    fscanf(infile, "%d", &sumap2);
    total = sumap1 + sumap2;
    fclose(infile);
    
    return total;
}

// Función para que el hijo sume su parte del vector
void sumarParte(int *vector, int inicio, int fin) {
    int suma = 0;
    FILE *outfile;
    
    // Calcular la suma de la parte asignada
    for (int i = inicio; i < fin; i++) {
        suma += vector[i];
    }
    
    // Abrir el archivo en modo append para no sobrescribir
    outfile = fopen("out.txt", "a");
    if (!outfile) {
        error("Error hijo archivo salida");
    }
    
    // Escribir el resultado parcial
    fprintf(outfile, "%d\n", suma);
    fclose(outfile);
    
    printf("Proceso hijo [PID: %d] calculó suma parcial: %d (índices %d a %d)\n", 
           getpid(), suma, inicio, fin - 1);
}

int main() {
    int *vector;
    int cantidadNumeros;
    int limites[2][2];  // Para almacenar los límites de cada hijo
    int delta;
    pid_t pid1, pid2;
    int status;
    
    // Eliminar archivo de salida anterior si existe
    remove("out.txt");
    
    // Leer los números del archivo de entrada
    printf("=== PROCESO PADRE [PID: %d] ===\n", getpid());
    printf("Leyendo números del archivo input.txt...\n");
    cantidadNumeros = leerNumeros("input.txt", &vector);
    printf("Total de números leídos: %d\n\n", cantidadNumeros);
    
    // Calcular los límites para cada proceso hijo
    delta = cantidadNumeros / 2;
    limites[0][0] = 0;                    // Hijo 1: inicio
    limites[0][1] = delta;                 // Hijo 1: fin
    limites[1][0] = limites[0][1];         // Hijo 2: inicio
    limites[1][1] = cantidadNumeros;       // Hijo 2: fin
    
    printf("División del trabajo:\n");
    printf("  Hijo 1: índices %d a %d\n", limites[0][0], limites[0][1] - 1);
    printf("  Hijo 2: índices %d a %d\n\n", limites[1][0], limites[1][1] - 1);
    
    // Crear primer proceso hijo
    pid1 = fork();
    
    if (pid1 < 0) {
        error("Error en la creación del primer hijo");
    } else if (pid1 == 0) {
        // Código del primer hijo
        printf("=== PRIMER HIJO [PID: %d, PPID: %d] ===\n", getpid(), getppid());
        sumarParte(vector, limites[0][0], limites[0][1]);
        free(vector);
        exit(0);
    } else {
        // El padre continúa y crea el segundo hijo
        pid2 = fork();
        
        if (pid2 < 0) {
            error("Error en la creación del segundo hijo");
        } else if (pid2 == 0) {
            // Código del segundo hijo
            printf("=== SEGUNDO HIJO [PID: %d, PPID: %d] ===\n", getpid(), getppid());
            sumarParte(vector, limites[1][0], limites[1][1]);
            free(vector);
            exit(0);
        } else {
            // Código del padre: esperar a ambos hijos
            printf("Padre esperando a que terminen los hijos...\n\n");
            
            // Esperar al primer hijo
            waitpid(pid1, &status, 0);
            printf("Primer hijo (PID: %d) terminó\n", pid1);
            
            // Esperar al segundo hijo
            waitpid(pid2, &status, 0);
            printf("Segundo hijo (PID: %d) terminó\n\n", pid2);
            
            // Leer los resultados y calcular el total
            int total = leerTotal();
            printf("=== RESULTADO FINAL ===\n");
            printf("La suma total de todos los números es: %d\n", total);
            
            // Verificación: calcular suma directamente para comparar
            int sumaVerificacion = 0;
            for (int i = 0; i < cantidadNumeros; i++) {
                sumaVerificacion += vector[i];
            }
            printf("Verificación (suma directa): %d\n", sumaVerificacion);
            
            if (total == sumaVerificacion) {
                printf("✓ El resultado es correcto!\n");
            } else {
                printf("✗ Error en el cálculo\n");
            }
            
            free(vector);
        }
    }
    
    return 0;
}