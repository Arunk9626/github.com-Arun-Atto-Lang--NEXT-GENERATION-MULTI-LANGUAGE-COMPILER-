//! Arun-Atto-Lang Secure Runtime Task Pool & Bounds-Checked Registry (Rust)
//! Exposes a C-ABI compatible handle for Astra native binaries.

use std::collections::VecDeque;
use std::sync::{Arc, Condvar, Mutex};
use std::thread;

#[repr(C)]
pub struct AstraTaskResult {
    pub status_code: i32,
    pub value: i64,
}

type TaskFn = extern "C" fn(i64) -> i64;

struct QueueState {
    tasks: VecDeque<(TaskFn, i64)>,
    shutdown: bool,
}

pub struct AstraTaskPool {
    state: Arc<(Mutex<QueueState>, Condvar)>,
    workers: Vec<thread::JoinHandle<()>>,
}

impl AstraTaskPool {
    pub fn new(num_threads: usize) -> Self {
        let count = num_threads.max(1).min(64);
        let state = Arc::new((
            Mutex::new(QueueState {
                tasks: VecDeque::new(),
                shutdown: false,
            }),
            Condvar::new(),
        ));

        let mut workers = Vec::with_capacity(count);
        for _ in 0..count {
            let shared = Arc::clone(&state);
            workers.push(thread::spawn(move || loop {
                let (lock, cvar) = &*shared;
                let mut guard = lock.lock().expect("task pool mutex poisoned");
                while guard.tasks.is_empty() && !guard.shutdown {
                    guard = cvar.wait(guard).expect("condvar wait failed");
                }
                if guard.shutdown && guard.tasks.is_empty() {
                    break;
                }
                if let Some((func, arg)) = guard.tasks.pop_front() {
                    drop(guard);
                    let _ = func(arg);
                }
            }));
        }

        Self { state, workers }
    }

    pub fn submit(&self, func: TaskFn, arg: i64) -> Result<(), &'static str> {
        let (lock, cvar) = &*self.state;
        let mut guard = lock.lock().map_err(|_| "lock poisoned")?;
        if guard.shutdown {
            return Err("task pool already shut down");
        }
        guard.tasks.push_back((func, arg));
        cvar.notify_one();
        Ok(())
    }
}

impl Drop for AstraTaskPool {
    fn drop(&mut self) {
        let (lock, cvar) = &*self.state;
        if let Ok(mut guard) = lock.lock() {
            guard.shutdown = true;
            cvar.notify_all();
        }
        for handle in self.workers.drain(..) {
            let _ = handle.join();
        }
    }
}

#[no_mangle]
pub extern "C" fn astra_pool_create(threads: usize) -> *mut AstraTaskPool {
    Box::into_raw(Box::new(AstraTaskPool::new(threads)))
}

#[no_mangle]
pub unsafe extern "C" fn astra_pool_destroy(pool: *mut AstraTaskPool) {
    if !pool.is_null() {
        drop(Box::from_raw(pool));
    }
}
