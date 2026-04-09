
#include <math.h>
#include <mpi.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define TOTAL_TASKS 1300
#define WORK_INTENSITY 1000
#define ITER_COUNT 1

#define TAG_REQUEST 1
#define TAG_TASK 2

int rank, size;

int tasks[TOTAL_TASKS];
int task_count = 0;

pthread_mutex_t lock;

double local_sum = 0.0;

volatile int local_done = 0;

int tasks_done = 0;

/* ===== ВЫЧИСЛЕНИЕ ===== */
void do_task(int task) {
  for (int i = 0; i < task; i++) {
    for (int j = 0; j < WORK_INTENSITY; j++) {
      local_sum += sin(i) * cos(j) + sqrt(i + j);
    }
  }
}

/* ===== SERVER THREAD ===== */
void* server_thread(void* arg) {
  MPI_Request req;
  MPI_Status status;
  int buffer;

  MPI_Irecv(&buffer, 1, MPI_INT, MPI_ANY_SOURCE, TAG_REQUEST, MPI_COMM_WORLD,
            &req);

  while (1) {
    int flag = 0;
    MPI_Test(&req, &flag, &status);

    if (flag) {
      int src = status.MPI_SOURCE;
      int task = -1;

      pthread_mutex_lock(&lock);
      if (task_count > 1) {
        task = tasks[--task_count];
      }
      pthread_mutex_unlock(&lock);

      if (task > 0) {
        printf("Rank %d -> Rank %d SEND task %d\n", rank, src, task);
      } else {
        printf("Rank %d -> Rank %d NO TASK\n", rank, src);
      }

      MPI_Send(&task, 1, MPI_INT, src, TAG_TASK, MPI_COMM_WORLD);

      MPI_Irecv(&buffer, 1, MPI_INT, MPI_ANY_SOURCE, TAG_REQUEST,
                MPI_COMM_WORLD, &req);
    }

    if (local_done) break;
  }

  return NULL;
}

/* ===== WORKER THREAD ===== */
void* worker_thread(void* arg) {
  while (1) {
    int task = -1;

    pthread_mutex_lock(&lock);
    if (task_count > 0) {
      task = tasks[--task_count];
    }
    pthread_mutex_unlock(&lock);

    if (task != -1) {
      do_task(task);
      tasks_done++;
    } else {
      int got_work = 0;

      for (int i = 0; i < size; i++) {
        if (i == rank) continue;

        int dummy = 0;
        MPI_Send(&dummy, 1, MPI_INT, i, TAG_REQUEST, MPI_COMM_WORLD);

        int new_task;
        MPI_Recv(&new_task, 1, MPI_INT, i, TAG_TASK, MPI_COMM_WORLD,
                 MPI_STATUS_IGNORE);

        if (new_task > 0) {
          printf("Rank %d GOT task %d from Rank %d\n", rank, new_task, i);

          do_task(new_task);
          tasks_done++;
          got_work = 1;
          break;
        }
      }

      if (!got_work) {
        int global_done = 0;
        int local_flag = 1;

        MPI_Allreduce(&local_flag, &global_done, 1, MPI_INT, MPI_LAND,
                      MPI_COMM_WORLD);

        if (global_done) break;
      }
    }
  }

  local_done = 1;
  return NULL;
}

/* ===== MAIN ===== */
int main(int argc, char** argv) {
  int provided;

  MPI_Init_thread(&argc, &argv, MPI_THREAD_MULTIPLE, &provided);

  if (provided < MPI_THREAD_MULTIPLE) {
    printf("MPI THREAD_MULTIPLE not supported\n");
    MPI_Abort(MPI_COMM_WORLD, 1);
  }

  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Comm_size(MPI_COMM_WORLD, &size);

  srand(time(NULL) + rank);

  pthread_mutex_init(&lock, NULL);

  double start = MPI_Wtime();

  for (int iter = 0; iter < ITER_COUNT; iter++) {
    /* === создаём задачи === */
    task_count = TOTAL_TASKS / size;
    tasks_done = 0;

    for (int i = 0; i < task_count; i++) {
      tasks[i] = (rand() % 1000) + (i % 100);
    }

    local_done = 0;

    pthread_t worker, server;

    pthread_create(&server, NULL, server_thread, NULL);
    pthread_create(&worker, NULL, worker_thread, NULL);

    pthread_join(worker, NULL);
    pthread_join(server, NULL);

    printf("Rank %d finished iter %d, tasks_done=%d\n", rank, iter, tasks_done);

    MPI_Barrier(MPI_COMM_WORLD);
  }

  /* ===== СБОР СТАТИСТИКИ ===== */
  int total_tasks_done = 0;
  MPI_Reduce(&tasks_done, &total_tasks_done, 1, MPI_INT, MPI_SUM, 0,
             MPI_COMM_WORLD);

  double global_sum = 0.0;
  MPI_Reduce(&local_sum, &global_sum, 1, MPI_DOUBLE, MPI_SUM, 0,
             MPI_COMM_WORLD);

  double end = MPI_Wtime();

  if (rank == 0) {
    printf("\n===========================\n");
    printf("Total time: %.4f sec\n", end - start);
    printf("Total tasks done: %d (expected ~%d)\n", total_tasks_done,
           TOTAL_TASKS);
    printf("Global sum: %e\n", global_sum);
    printf("===========================\n");
  }

  MPI_Finalize();
  return 0;
}
