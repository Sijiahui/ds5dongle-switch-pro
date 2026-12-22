typedef int StaticSemaphore_t;
typedef int *SemaphoreHandle_t;
#define xSemaphoreCreateCountingStatic(n,i,p) (p)
#define xSemaphoreGiveFromISR(s,w) ((void)(w))
