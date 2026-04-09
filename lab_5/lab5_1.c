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
#define TAG_BATCH_TASKS 3  // новый тег для пакетной передачи задач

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

/* ===== SERVER THREAD (обновлён для отправки половины задач) ===== */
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

      pthread_mutex_lock(&lock);

      int tasks_to_send = 0;
      int batch_tasks[TOTAL_TASKS];  // массив для задач, которые отправим

      if (task_count > 0) {
        // Отправляем ПОЛОВИНУ задач (но минимум 1)
        tasks_to_send = task_count / 2;
        if (tasks_to_send == 0 && task_count > 0) {
          tasks_to_send = 1;  // если всего 1 задача, отдаём её
        }

        // Забираем задачи из конца массива (LIFO)
        for (int i = 0; i < tasks_to_send; i++) {
          batch_tasks[i] = tasks[--task_count];
        }

        printf("Rank %d -> Rank %d SEND %d tasks (had %d left)\n", rank, src,
               tasks_to_send, task_count + tasks_to_send);
      } else {
        printf("Rank %d -> Rank %d NO TASKS\n", rank, src);
      }

      pthread_mutex_unlock(&lock);

      if (tasks_to_send > 0) {
        // Отправляем количество задач
        MPI_Send(&tasks_to_send, 1, MPI_INT, src, TAG_TASK, MPI_COMM_WORLD);
        // Отправляем сами задачи
        MPI_Send(batch_tasks, tasks_to_send, MPI_INT, src, TAG_BATCH_TASKS,
                 MPI_COMM_WORLD);
      } else {
        int no_task = 0;
        MPI_Send(&no_task, 1, MPI_INT, src, TAG_TASK, MPI_COMM_WORLD);
      }

      MPI_Irecv(&buffer, 1, MPI_INT, MPI_ANY_SOURCE, TAG_REQUEST,
                MPI_COMM_WORLD, &req);
    }

    if (local_done) break;
  }

  return NULL;
}

/* ===== WORKER THREAD (обновлён для воровства половины задач) ===== */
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

      // Пытаемся украсть задачи у других процессов
      for (int i = 0; i < size; i++) {
        if (i == rank) continue;

        int dummy = 0;
        MPI_Send(&dummy, 1, MPI_INT, i, TAG_REQUEST, MPI_COMM_WORLD);

        int batch_size;
        MPI_Recv(&batch_size, 1, MPI_INT, i, TAG_TASK, MPI_COMM_WORLD,
                 MPI_STATUS_IGNORE);

        if (batch_size > 0) {
          // Получаем украденные задачи
          int stolen_tasks[TOTAL_TASKS];
          MPI_Recv(stolen_tasks, batch_size, MPI_INT, i, TAG_BATCH_TASKS,
                   MPI_COMM_WORLD, MPI_STATUS_IGNORE);

          printf("Rank %d GOT %d tasks from Rank %d\n", rank, batch_size, i);

          // Выполняем украденные задачи
          for (int j = 0; j < batch_size; j++) {
            do_task(stolen_tasks[j]);
            tasks_done++;
          }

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

    printf("Rank %d initial tasks: %d\n", rank, task_count);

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