#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

#define IDX(i, j) ((i) * nx + (j))

int count_neighbors(char *grid, int i, int j, int nx, int local_rows, int rank,
                    int size) {
  int sum = 0;

  if (!(i == 1 && rank == 0)) {
    if (j > 0) sum += grid[IDX(i - 1, j - 1)];
    sum += grid[IDX(i - 1, j)];
    if (j < nx - 1) sum += grid[IDX(i - 1, j + 1)];
  }

  if (j > 0) sum += grid[IDX(i, j - 1)];
  if (j < nx - 1) sum += grid[IDX(i, j + 1)];

  if (!(i == local_rows && rank == size - 1)) {
    if (j > 0) sum += grid[IDX(i + 1, j - 1)];
    sum += grid[IDX(i + 1, j)];
    if (j < nx - 1) sum += grid[IDX(i + 1, j + 1)];
  }

  return sum;
}

int main(int argc, char **argv) {
  MPI_Init(&argc, &argv);

  int rank, size;
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Comm_size(MPI_COMM_WORLD, &size);

  int nx = atoi(argv[1]);
  int ny = atoi(argv[2]);
  int iter_max = atoi(argv[3]);

  int rows = ny / size;
  int rest = ny % size;

  int local_rows = rows + (rank < rest);

  int top = rank - 1;
  int bottom = rank + 1;

  if (top < 0) top = MPI_PROC_NULL;
  if (bottom >= size) bottom = MPI_PROC_NULL;

  int height = local_rows + 2;

  char *grid = malloc(height * nx);
  char *new_grid = malloc(height * nx);

  srand(1234 + rank);

  for (int i = 1; i <= local_rows; i++)
    for (int j = 0; j < nx; j++) grid[IDX(i, j)] = rand() % 2;

  double start = MPI_Wtime();

  for (int iter = 0; iter < iter_max; iter++) {
    MPI_Request req[4];

    MPI_Irecv(&grid[IDX(0, 0)], nx, MPI_CHAR, top, 0, MPI_COMM_WORLD, &req[0]);
    MPI_Irecv(&grid[IDX(local_rows + 1, 0)], nx, MPI_CHAR, bottom, 0,
              MPI_COMM_WORLD, &req[1]);

    MPI_Isend(&grid[IDX(1, 0)], nx, MPI_CHAR, top, 0, MPI_COMM_WORLD, &req[2]);
    MPI_Isend(&grid[IDX(local_rows, 0)], nx, MPI_CHAR, bottom, 0,
              MPI_COMM_WORLD, &req[3]);

    for (int i = 2; i <= local_rows - 1; i++)
      for (int j = 0; j < nx; j++) {
        int n = count_neighbors(grid, i, j, nx, local_rows, rank,
                                size); 

        if (grid[IDX(i, j)])
          new_grid[IDX(i, j)] = (n == 2 || n == 3);
        else
          new_grid[IDX(i, j)] = (n == 3);
      }

    MPI_Waitall(4, req, MPI_STATUSES_IGNORE);
    int boundary_rows[2] = {1, local_rows};
    for (int i_b = 0; i < 2; i++) {
      i = boundary_rows[i_b];
      for (int j = 0; j < nx; j++) {
        int n = count_neighbors(grid, i, j, nx, local_rows, rank,
                                size);  
        if (grid[IDX(i, j)])
          new_grid[IDX(i, j)] = (n == 2 || n == 3);
        else
          new_grid[IDX(i, j)] = (n == 3);
      }
    }
  
    char *tmp = grid;
    grid = new_grid;
    new_grid = tmp;
  }

  double end = MPI_Wtime();
  double time = end - start;

  double max_time;

  MPI_Reduce(&time, &max_time, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);

  if (rank == 0) printf("Time: %f\n", max_time);

  free(grid);
  free(new_grid);

  MPI_Finalize();
  return 0;
}

