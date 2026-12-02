#ifndef STUB_PROC_FS_H
#define STUB_PROC_FS_H
#include <linux/kernel.h>

struct proc_dir_entry { int unused; };
struct proc_ops {
	ssize_t_ (*proc_read)(struct file *, char __user *, size_t, loff_t *);
};
static inline struct inode *file_inode(struct file *f)
{ (void)f; return NULL; }
static inline struct proc_dir_entry *proc_create_data(const char *n, unsigned short m,
						      struct proc_dir_entry *p,
						      const struct proc_ops *o,
						      void *d)
{ (void)n; (void)m; (void)p; (void)o; (void)d; return (struct proc_dir_entry *)1; }
static inline void proc_remove(struct proc_dir_entry *p) { (void)p; }
#endif
