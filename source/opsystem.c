
#include "opsystem.h"


/****************************************************************************
 *                                                                          *
 *  MS Windows (WIN32) Implementation                                       *
 *                                                                          *
 ****************************************************************************/

#ifdef _WIN32

#include <sys/stat.h>
#include <sys/types.h>

#include <windows.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

struct _sOSSEMAHANDLE
{
  HANDLE sema;
};

struct _sOSTASKHANDLE
{
  HANDLE task;
  DWORD  id;
};


OSSEM_t OsSemaCreate(int count)
{
  OSSEM_t sem;

  sem = (OSSEM_t)calloc(1, sizeof(struct _sOSSEMAHANDLE));
  if (sem == NULL)
    return NULL;

  sem->sema = CreateSemaphore(NULL,count,count+1000,NULL);
  if (sem->sema == NULL)
  {
    free(sem);
    return NULL;
  }
  
  return sem;
} 


int OsSemaDelete(OSSEM_t hsem)
{
  if (hsem == NULL)
    return -1;

  CloseHandle(hsem->sema);
  free(hsem);
  return 0;
}


int OsSemaSignal(OSSEM_t hsem)
{
  if (hsem == NULL)
    return -1;

  return (ReleaseSemaphore(hsem->sema, 1, NULL) != 0) ? 0 : -1;
}


int OsSemaWait(OSSEM_t hsem)
{
  if (hsem == NULL)
    return -1;

  return (WaitForSingleObject(hsem->sema, INFINITE) == WAIT_FAILED) ? -1 : 0;
}


int OsSemaWaitTimeout(OSSEM_t hsem, int milliseconds)
{
  DWORD ret;

  if (hsem == NULL)
    return -1;

  ret = WaitForSingleObject(hsem->sema, (DWORD)milliseconds);
  if (ret == WAIT_TIMEOUT)
    return 1;  // timeout
  
  return (ret == WAIT_OBJECT_0) ? 0 : -1;   // ok(0) or error(-1)
}


OSTASK_t OsTaskCreate(OSTASKFUNC_t pFunc, void* pArgs)
{
  OSTASK_t htask;

  htask = (OSTASK_t)calloc(1, sizeof(struct _sOSTASKHANDLE));
  if (htask == NULL)
    return NULL;

  htask->task = CreateThread(NULL, 0,
                             (LPTHREAD_START_ROUTINE)pFunc,
                             pArgs, 0, &htask->id);

  if (htask->task == NULL)
  {
    free(htask);
    return NULL;
  }

  return htask;
}


void OsTaskExit(int exitcode)
{
  ExitThread((DWORD)exitcode);
}


#endif /* _WIN32 */





/****************************************************************************
 *                                                                          *
 *  LINUX Implementation                                                    *
 *                                                                          *
 ****************************************************************************/

#ifdef _LINUX

#include <sys/time.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <stdarg.h>
#include <pthread.h>
#include <semaphore.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/stat.h>

/**********************************************************/
/* ---------------------------------------------------------------------
 * Portable counting semaphore.
 *
 * Darwin declares the unnamed POSIX semaphore API but does not implement
 * it: sem_init() always fails with ENOSYS, and sem_timedwait() does not
 * exist at all. Emulate with mutex + condition variable there.
 * ------------------------------------------------------------------- */
#ifdef _NO_POSIX_SEM

typedef struct
{
  pthread_mutex_t mutex;
  pthread_cond_t  cond;
  unsigned int    count;
} possem_t;

static int possem_init(possem_t *s, unsigned int value)
{
  if (pthread_mutex_init(&s->mutex, NULL) != 0)
    return -1;
  if (pthread_cond_init(&s->cond, NULL) != 0)
  {
    pthread_mutex_destroy(&s->mutex);
    return -1;
  }
  s->count = value;
  return 0;
}

static int possem_destroy(possem_t *s)
{
  pthread_cond_destroy(&s->cond);
  pthread_mutex_destroy(&s->mutex);
  return 0;
}

static int possem_post(possem_t *s)
{
  pthread_mutex_lock(&s->mutex);
  s->count++;
  pthread_cond_signal(&s->cond);
  pthread_mutex_unlock(&s->mutex);
  return 0;
}

static int possem_wait(possem_t *s)
{
  pthread_mutex_lock(&s->mutex);
  while (s->count == 0)              /* loop guards spurious wakeups */
    pthread_cond_wait(&s->cond, &s->mutex);
  s->count--;
  pthread_mutex_unlock(&s->mutex);
  return 0;
}

/* POSIX semantics: 0 on success, -1 with errno==ETIMEDOUT on expiry */
static int possem_timedwait(possem_t *s, const struct timespec *abstime)
{
  int rc = 0, ret = 0;

  pthread_mutex_lock(&s->mutex);
  while (s->count == 0 && rc == 0)
    rc = pthread_cond_timedwait(&s->cond, &s->mutex, abstime);

  if (s->count > 0)
  {
    s->count--;
  }
  else
  {
    errno = rc;                      /* ETIMEDOUT, or another cond error */
    ret = -1;
  }
  pthread_mutex_unlock(&s->mutex);
  return ret;
}

#else  /* real POSIX semaphores */

typedef sem_t possem_t;

static inline int possem_init(possem_t *s, unsigned int value)
  { return sem_init(s, 0, value); }
static inline int possem_destroy(possem_t *s)
  { return sem_destroy(s); }
static inline int possem_post(possem_t *s)
  { return sem_post(s); }
static inline int possem_wait(possem_t *s)
  { return sem_wait(s); }
static inline int possem_timedwait(possem_t *s, const struct timespec *abstime)
  { return sem_timedwait(s, abstime); }

#endif /* _NO_POSIX_SEM */
/**********************************************************/


struct _sOSSEMAHANDLE
{
  possem_t  sem;
};

struct _sOSTASKHANDLE
{
  pthread_t       hthread;
  OSTASKFUNC_t    func;
  void            *arg;
  possem_t           sem;
};


OSSEM_t OsSemaCreate(int count)
{
  OSSEM_t sem;
  
  sem = (OSSEM_t)calloc(1, sizeof(struct _sOSSEMAHANDLE));
  if (sem == NULL)
    return NULL;
  
  if (possem_init(&sem->sem, (unsigned int)count) != 0)
  {
    free(sem);
    return NULL;
  }

  return sem;
} 


int OsSemaDelete(OSSEM_t hsem)
{
  if (hsem == NULL)
    return -1;
  
  possem_destroy(&hsem->sem);
  free(hsem);
  return 0;
}


int OsSemaSignal(OSSEM_t hsem)
{
  if (hsem == NULL)
    return -1;

  possem_post(&hsem->sem);
  return 0;
}


int OsSemaWait(OSSEM_t hsem)
{
  if (hsem == NULL)
    return -1;

  possem_wait(&hsem->sem);
  return 0;
}


int OsSemaWaitTimeout(OSSEM_t hsem, int milliseconds)
{
  struct timespec ts;
  int ret;

  if (hsem == NULL)
    return -1;

  clock_gettime(CLOCK_REALTIME, &ts);
  
  ts.tv_sec += milliseconds / 1000;
  milliseconds %= 1000;
  ts.tv_nsec += milliseconds * 1000000;
  if (ts.tv_nsec >= 1000000000)
  {
    ts.tv_nsec -= 1000000000;
    ts.tv_sec++;
  }

  ret = possem_timedwait(&hsem->sem, &ts);
  if ((ret == -1) && (errno == ETIMEDOUT))
    return 1; // timeout
  
  if (ret != 0)
    return -1;  // any other error

  return 0;  // ok
}


static void* pthread_new_task(void *arg)
{
  OSTASK_t htask = (OSTASK_t)arg;
  long ret;
  possem_post(&htask->sem);
  ret = (long) (htask->func)(htask->arg);
  return (void*) ret;
}
  

OSTASK_t OsTaskCreate(OSTASKFUNC_t pFunc, void* pArgs)
{
  OSTASK_t htask;
  
  htask = (OSTASK_t)calloc(1, sizeof(struct _sOSTASKHANDLE));
  if (htask == NULL)
    return NULL;

  htask->func = pFunc;
  htask->arg = pArgs;
  
  if (possem_init(&htask->sem, 0) != 0)
  {
    free(htask);
    return NULL;
  }

  if (pthread_create(&htask->hthread, NULL, pthread_new_task, (void*)htask) != 0)
  {
    possem_destroy(&htask->sem);
    free(htask);
    return NULL;
  }

  possem_wait(&htask->sem);
  possem_destroy(&htask->sem);
  return htask;
}


void OsTaskExit(int exitcode)
{
  long rc = (long)exitcode;
  pthread_exit((void*)rc);
}


#endif /* _LINUX */
