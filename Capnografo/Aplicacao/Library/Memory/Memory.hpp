/**
 ******************************************************************************
 * @file    : Memory.h
 * @brief   :
 * @author  : Samuel
 * @date    : 23 de fev de 2023
 ******************************************************************************
 */
#ifndef LIB_MEMORY_H_
#define LIB_MEMORY_H_

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define LOG(x)

typedef struct {
    union {
        struct {
            uint32_t used : 1;    /* 1: if the entry is used*/
            uint32_t d_size : 31; /* Size of the data*/
        }s;
        uint32_t header; /* The header (used + d_size)*/
    } header;
    uint8_t first_data; /*First data byte in the allocated data (Just for easily create a pointer)*/
}mem_ent_t;

typedef struct
{
    uint32_t free_cnt;
    uint32_t free_size; /**< Size of available memory*/
    uint32_t free_biggest_size;
    uint32_t used_cnt;
    uint32_t max_used; /**< Max size of Heap memory used*/
    uint8_t  used_pct; /**< Percentage used*/
    uint8_t  frag_pct; /**< Amount of fragmentation*/
}memMonitor_t;


template <size_t CAPACITY>
class Memory
{
public:
    Memory()
    {
        m_size = CAPACITY;
        m_total_size = CAPACITY;

        mem_ent_t * full = reinterpret_cast<mem_ent_t *>(m_work_mem);
        full->header.s.used = 0;
        /*The total mem size reduced by the first header and the close patterns */
        full->header.s.d_size = m_size - sizeof(uint32_t);
    }

    /**
      * Allocate a memory dynamically
      * @param size size of the memory to allocate in bytes
      * @return pointer to the allocated memory
      */
    void *alloc(size_t size)
    {
        if(size == 0)
            return NULL;

        /*Round the size up to 0x3*/
        size = (size + 0x3) & (~0x3);
        void * alloc = NULL;

        /*Use the built-in allocators*/
        mem_ent_t * e = NULL;

        /* Search for a appropriate entry*/
        do
        {
            /* Get the next entry*/
            e = ent_get_next(e);
            /*If there is next entry then try to allocate there*/
            if(e != NULL)
            {
                alloc = ent_alloc(e, size);
            }
            /* End if there is not next entry OR the alloc. is successful*/
        } while(e != NULL && alloc == NULL);

        if(alloc == NULL)
            LOG("Couldn't allocate memory");
        else
            /* just a safety check, should always be true */
            if((uintptr_t) alloc > (uintptr_t) m_work_mem)
                if((((uintptr_t) alloc - (uintptr_t) m_work_mem) + size) > m_size)
                    m_size = ((uintptr_t) alloc - (uintptr_t) m_work_mem) + size;


        return alloc;
    }


    /**
      * Free an allocated data
      * @param data pointer to an allocated memory
      */
    void free(const void * data)
    {
        if(data == NULL) return;

        /*e points to the header*/
        mem_ent_t * e = (mem_ent_t *)((uint8_t *)data - sizeof(uint32_t));
        e->header.s.used = 0;
    }

    /**
      * Reallocate a memory with a new size. The old content will be kept.
      * @param data pointer to an allocated memory.
      * Its content will be copied to the new memory block and freed
      * @param new_size the desired new size in byte
      * @return pointer to the new memory
      */

    void * realloc(void * data_p, size_t new_size)
    {
        /*Round the size up to 0x3*/
        new_size = (new_size + 0x3) & (~0x3);

        /*data_p could be previously freed pointer (in this case it is invalid)*/
        if(data_p != NULL)
        {
            mem_ent_t * e = (mem_ent_t *)((uint8_t *)data_p - sizeof(uint32_t));
            if(e->header.s.used == 0)
                data_p = NULL;
        }
        mem_ent_t * es = (mem_ent_t *)((uint8_t *)data_p - sizeof(uint32_t));

        uint32_t old_size = es->header.s.d_size;

        if(old_size == new_size) return data_p; /*Also avoid reallocating the same memory*/

        /* Truncate the memory if the new size is smaller. */
        if(new_size < old_size)
        {
            mem_ent_t * e = (mem_ent_t *)((uint8_t *)data_p - sizeof(uint32_t));
            ent_trunc(e, new_size);
            return &e->first_data;
        }

        void * new_p = alloc(new_size);
        if(new_p == NULL)
        {
            LOG("Couldn't allocate memory");
            return NULL;
        }

        if(data_p != NULL)
        {
            /*Copy the old data to the new. Use the smaller size*/
            if(old_size != 0 && new_size != 0)
                memcpy(new_p, data_p, (((new_size) < (old_size) ? (new_size) : (old_size))));

            free(data_p);
        }

        return new_p;
    }

    /**
      * Join the adjacent free memory blocks
      */
    void defrag(void)
    {
        mem_ent_t * e_free;
        mem_ent_t * e_next;
        e_free = ent_get_next(NULL);

        while(1)
        {
            /*Search the next free entry*/
            while(e_free != NULL)
            {
                if(e_free->header.s.used != 0)
                {
                    e_free = ent_get_next(e_free);
                }
                else {
                    break;
                }
            }

            if(e_free == NULL)
                return;

            /*Joint the following free entries to the free*/
            e_next = ent_get_next(e_free);
            while(e_next != NULL)
            {
                if(e_next->header.s.used == 0)
                {
                    e_free->header.s.d_size += e_next->header.s.d_size + sizeof(e_next->header);
                }
                else
                {
                    break;
                }

                e_next = ent_get_next(e_next);
            }

            if(e_next == NULL) return;

            /*Continue from the lastly checked entry*/
            e_free = e_next;
        }
    }

    /**
      * Give information about the work memory of dynamic allocation
      * @param mon_p pointer to a dm_mon_p variable,
      *              the result of the analysis will be stored here
      */
    void  monitor(memMonitor_t &monitor)
    {
        /*Init the data*/
        mem_ent_t * e;
        e = ent_get_next(NULL);

        monitor.free_cnt =
                monitor.free_size =
                monitor.free_biggest_size =
                monitor.used_cnt =
                monitor.max_used =
                monitor.used_pct =
                monitor.frag_pct  = 0; /**< Amount of fragmentation*/

        while(e != NULL)
        {
            if(e->header.s.used == 0)
            {
                monitor.free_cnt++;
                monitor.free_size += e->header.s.d_size;
                if(e->header.s.d_size > monitor.free_biggest_size)
                    monitor.free_biggest_size = e->header.s.d_size;
            }
            else
                monitor.used_cnt++;

            e = ent_get_next(e);
        }

        monitor.max_used = m_size;
        monitor.used_pct = 100 - (100U * monitor.free_size) / m_total_size;

        if(monitor.free_size > 0)
        {
            monitor.frag_pct = monitor.free_biggest_size * 100U / monitor.free_size;
            monitor.frag_pct = 100 - monitor.frag_pct;
        }
        else
            monitor.frag_pct = 0; /*no fragmentation if all the RAM is used*/
    }


private:
    uint8_t m_work_mem[CAPACITY];
    uint32_t m_size;
    uint32_t m_total_size; /**< Total heap size*/

    /**
      * Give the next entry after 'act_e'
      * @param act_e pointer to an entry
      * @return pointer to an entry after 'act_e'
      */
    mem_ent_t * ent_get_next(mem_ent_t * act_e)
    {
        mem_ent_t * next_e = NULL;

        if(act_e == NULL) /*NULL means: get the first entry*/
            next_e = (mem_ent_t *)m_work_mem;
        else
        {   /*Get the next entry */
            uint8_t * data = &act_e->first_data;
            next_e         = (mem_ent_t *)&data[act_e->header.s.d_size];

            if(&next_e->first_data >= &m_work_mem[m_size])
                next_e = NULL;
        }

        return next_e;
    }

    /**
      * Try to do the real allocation with a given size
      * @param e try to allocate to this entry
      * @param size size of the new memory in bytes
      * @return pointer to the allocated memory or NULL if not enough memory in the entry
      */
    void * ent_alloc(mem_ent_t * e, size_t size)
    {
        void * alloc = NULL;
        /*If the memory is free and big enough then use it */
        if(e->header.s.used == 0 && e->header.s.d_size >= size) {
            /*Truncate the entry to the desired size */
            ent_trunc(e, size);
            e->header.s.used = 1;

            /*Save the allocated data*/
            alloc = &e->first_data;
        }

        return alloc;
    }

    /**
      * Truncate the data of entry to the given size
      * @param e Pointer to an entry
      * @param size new size in bytes
      */
    void ent_trunc(mem_ent_t * e, size_t size)
    {
        /*Round the size up to 0x3*/
        size = (size + 0x3) & (~0x3);

        /*Don't let empty space only for a header without data*/
        if(e->header.s.d_size == size + sizeof(uint32_t))
            size = e->header.s.d_size;

        /* Create the new entry after the current if there is space for it */
        if(e->header.s.d_size != size)
        {
            uint8_t * e_data            = &e->first_data;
            mem_ent_t * after_new_e   	= (mem_ent_t *)&e_data[size];
            after_new_e->header.s.used  = 0;
            after_new_e->header.s.d_size= (uint32_t)e->header.s.d_size - size - sizeof(uint32_t);

            /* Set the new size for the original entry */
            e->header.s.d_size = (uint32_t)size;
        }
    }
};



#endif /* LIB_MEMORY_H_ */
