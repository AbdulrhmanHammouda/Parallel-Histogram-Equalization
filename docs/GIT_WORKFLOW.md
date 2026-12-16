# Git & Team Collaboration Workflow

Follow this workflow so all teammates can work on **Sequential**, **OpenMP**, **MPI**, **Benchmarks**, and **Report** at the same time without overwriting each other's files.

---

## 1. Branching Strategy

Never commit directly to `main` once initial setup is pushed. Create a dedicated branch for each area of work:

| Branch Name | Purpose |
| :--- | :--- |
| `main` | Stable, verified code and final report only |
| `feat/common-io` | Shared image I/O and helper utilities in `common/` |
| `feat/sequential` | Sequential implementation in `src/sequential/` |
| `feat/openmp` | OpenMP implementation in `src/openmp/` |
| `feat/mpi` | MPI implementation in `src/mpi/` |
| `docs/benchmarks-report` | Benchmark results, charts, screenshots, and report |

---

## 2. Daily Workflow for Every Teammate

1. **Sync `main` before starting work:**
   - Switch to `main` and pull the latest changes.
2. **Create or switch to your feature branch:**
   - Example: `git checkout -b feat/openmp`
3. **Only edit files inside your owned folder** (`src/openmp/`, `src/mpi/`, etc.) unless coordinating changes in `common/`.
4. **Commit small, clear changes:**
   - Use clear commit messages, e.g.:
     - `feat(sequential): implement histogram and CDF calculation`
     - `feat(openmp): add thread-private histogram reduction`
     - `feat(mpi): handle non-divisible image sizes with Scatterv/Gatherv`
     - `docs(report): add execution time comparison charts`
5. **Push your branch and open a Pull Request (PR) on GitHub:**
   - Have at least one teammate review and verify it compiles/matches Sequential output before merging into `main`.

---

## 3. Rules to Avoid Repo Issues

- **Do NOT commit compiled binaries** (`.exe`, `.o`, `.obj`, `build/`) — `.gitignore` already excludes them.
- **Do NOT commit huge output images.** Only the 10 curated samples in `data/output/` (per approach) and the report screenshots in `report/screenshots/` are tracked; large benchmark outputs stay local.
- **Keep `common/` changes coordinated** — if someone updates a shared header or I/O helper, notify the team and merge `feat/common-io` into `main` first so everyone can rebase/merge from `main`.
- **Test before merging:** Every PR touching `src/openmp/` or `src/mpi/` should verify that output matches `src/sequential/`.
