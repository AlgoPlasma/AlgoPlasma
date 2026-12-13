# Original HEMPT algorithm and scripts by Zhaoyan Tian.
"""06 — Consolidated SQLite/CSV diagnostics, best model, plots and logs."""
import csv
from importlib.util import find_spec
import json
import shutil
import sqlite3
from pathlib import Path
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
import numpy as np

FIELDS = ['index','t_up_mm','t_exit_mm','s_start_mm','s_end_mm','status','message','H_mm','H_ref_mm','f1',
          'B0_T','Rm_up','Rm_exit','axis_zero_z_mm','delta_z0_mm',
          'zc_mm','angle_to_normal_deg','upstream_termination','exit_termination',
          'axis_location_constraint_enabled','mirror_diagnostics_status','mirror_diagnostics_message',
          'exit_axis_B_T','exit_axis_Bz_T','J_body','J_body_limit','J_body_margin','J_body_passes',
          'J_body_numerator_T2_mm3_over_2pi','J_body_denominator_T2_mm3_over_2pi',
          'body_r_min_mm','body_r_max_mm','body_z_min_mm','body_z_max_mm',
          'body_r_samples','body_z_samples','body_step_requested_mm','parallelity_max_abs_Br_over_B',
          'parallelity_mean_abs_Br_over_B','parallelity_weak_field_samples_excluded','parallelity_status',
          'material_safety_status','constraint_residuals','elapsed_seconds']

TEXT_FIELDS = {'status','message','upstream_termination','exit_termination',
               'parallelity_status','material_safety_status','constraint_residuals',
               'mirror_diagnostics_status','mirror_diagnostics_message'}


def initialize_database(path):
    """One run database: per-case diagnostics and full channel/body field grids."""
    fields = ', '.join(f'"{name}" {"TEXT" if name in TEXT_FIELDS else "REAL"}'
                       for name in FIELDS if name != 'index')
    with sqlite3.connect(path) as db:
        db.execute('PRAGMA foreign_keys=ON')
        db.execute(f'CREATE TABLE IF NOT EXISTS evaluations ("index" INTEGER PRIMARY KEY, {fields}, record_json TEXT NOT NULL)')
        for table in ('field_samples', 'body_field_samples', 'upstream_wall_samples'):
            db.execute(f'''CREATE TABLE IF NOT EXISTS {table} (
                evaluation_index INTEGER NOT NULL REFERENCES evaluations("index"),
                r_mm REAL NOT NULL, z_mm REAL NOT NULL,
                Br_T REAL NOT NULL, Bz_T REAL NOT NULL, B_T REAL NOT NULL,
                PRIMARY KEY (evaluation_index, r_mm, z_mm))''')
        db.execute('''CREATE TABLE IF NOT EXISTS separatrix_samples (
            evaluation_index INTEGER NOT NULL REFERENCES evaluations("index"),
            r_mm REAL NOT NULL, z_mm REAL NOT NULL, total_flux_Phi_Wb REAL NOT NULL,
            Br_T REAL NOT NULL, Bz_T REAL NOT NULL,
            PRIMARY KEY (evaluation_index, r_mm))''')
        db.execute('''CREATE TABLE IF NOT EXISTS mirror_samples (
            evaluation_index INTEGER NOT NULL REFERENCES evaluations("index"),
            branch TEXT NOT NULL, s_mm REAL NOT NULL, r_mm REAL NOT NULL, z_mm REAL NOT NULL,
            Br_T REAL NOT NULL, Bz_T REAL NOT NULL, B_T REAL NOT NULL,
            PRIMARY KEY (evaluation_index, branch, s_mm))''')
        db.execute('''CREATE TABLE IF NOT EXISTS case_details (
            evaluation_index INTEGER NOT NULL REFERENCES evaluations("index"),
            name TEXT NOT NULL, content_json TEXT NOT NULL,
            PRIMARY KEY (evaluation_index, name))''')


def append_database(path, row, model_dir=None):
    """Atomically store one evaluation and all available field samples."""
    names = FIELDS + ['record_json']
    values = []
    for name in FIELDS:
        value = row.get(name)
        if isinstance(value, (list, dict)):
            value = json.dumps(value, ensure_ascii=False, allow_nan=False)
        values.append(value)
    values.append(json.dumps(row, ensure_ascii=False, allow_nan=False))
    columns = ', '.join('"' + name + '"' for name in names)
    placeholders = ', '.join('?' for _ in names)
    model = Path(model_dir) if model_dir is not None else None
    with sqlite3.connect(path) as db:
        db.execute('PRAGMA foreign_keys=ON')
        db.execute(f'INSERT INTO evaluations ({columns}) VALUES ({placeholders})', values)
        # A written diagnostics.json signals that both grid exports completed.
        if model is not None and (model / 'diagnostics.json').is_file():
            for filename, table in (('field_grid.csv','field_samples'),
                                    ('body_field_grid.csv','body_field_samples')):
                with (model / filename).open(newline='', encoding='utf-8') as f:
                    reader = csv.DictReader(f)
                    db.executemany(f'INSERT INTO {table} VALUES (?,?,?,?,?,?)',
                                   ((int(row['index']), float(sample['r_mm']), float(sample['z_mm']),
                                     float(sample['Br_T']), float(sample['Bz_T']), float(sample['B_T']))
                                    for sample in reader))
        if model is not None and (model / 'upstream_wall_field.csv').is_file():
            with (model / 'upstream_wall_field.csv').open(newline='', encoding='utf-8') as f:
                db.executemany('INSERT INTO upstream_wall_samples VALUES (?,?,?,?,?,?)',
                               ((int(row['index']), float(s['r_mm']), float(s['z_mm']),
                                 float(s['Br_T']), float(s['Bz_T']), float(s['B_T']))
                                for s in csv.DictReader(f)))
        if model is not None:
            path = model / 'separatrix_points.csv'
            if path.is_file():
                with path.open(newline='', encoding='utf-8') as f:
                    reader = csv.DictReader(f)
                    db.executemany('INSERT INTO separatrix_samples VALUES (?,?,?,?,?,?)',
                                   ((int(row['index']), float(s['r_mm']), float(s['z_mm']),
                                     float(s['total_flux_Phi_Wb']), float(s['Br_smoothed_T']),
                                     float(s['Bz_smoothed_T'])) for s in reader))
            for branch in ('upstream', 'exit'):
                path = model / f'mirror_{branch}_path.csv'
                if path.is_file():
                    with path.open(newline='', encoding='utf-8') as f:
                        reader = csv.DictReader(f)
                        db.executemany('INSERT INTO mirror_samples VALUES (?,?,?,?,?,?,?,?)',
                                       ((int(row['index']), branch, float(s['s_mm']), float(s['r_mm']),
                                         float(s['z_mm']), float(s['Br_T']), float(s['Bz_T']),
                                         float(s['B_T'])) for s in reader))
            for name in ('geometry', 'location_check', 'diagnostics', 'separatrix_metrics', 'magnetic_metrics'):
                path = model / (name + '.json')
                if path.is_file():
                    db.execute('INSERT INTO case_details VALUES (?,?,?)',
                               (int(row['index']), name, path.read_text(encoding='utf-8')))


def append_run_log(path, row, log_path=None):
    """Combine solver logs in one file without retaining per-case folders."""
    with Path(path).open('a', encoding='utf-8') as out:
        out.write(f"\n=== evaluation {row['index']} "
                  f"t_up={row['t_up_mm']} t_exit={row['t_exit_mm']} s_start={row['s_start_mm']} "
                  f"s_end={row['s_end_mm']} "
                  f"status={row['status']} ===\n")
        if row.get('message'):
            out.write(f"{row['message']}\n")
        if log_path is not None and Path(log_path).is_file():
            with Path(log_path).open(encoding='utf-8', errors='replace') as source:
                shutil.copyfileobj(source, out)


def write_json(path, data):
    Path(path).write_text(json.dumps(data, ensure_ascii=False, indent=2, allow_nan=False)+'\n', encoding='utf-8')


def append_evaluation(path, row):
    path = Path(path)
    with path.open('a', newline='', encoding='utf-8-sig') as f:
        writer = csv.DictWriter(f, fieldnames=FIELDS, extrasaction='ignore')
        if f.tell() == 0: writer.writeheader()
        writer.writerow(row)


def snapshot_sources(target, source_dir):
    target.mkdir()
    for name in ("geometry.py", "optimizer.py", "results.py"):
        shutil.copy2(Path(source_dir) / name, target / name)
    for module in ("femm_solver", "field_analysis", "physics_constraints"):
        shutil.copy2(find_spec(module).origin, target / f"{module}.py")


def render_field(model_dir, target, label):
    path = Path(model_dir)/'field_grid.csv'
    if not path.exists(): return
    grid = np.genfromtxt(path, delimiter=',', names=True)
    rs, zs = np.unique(grid['r_mm']), np.unique(grid['z_mm'])
    mag = grid['B_T'].reshape(len(zs),len(rs))
    fig, ax = plt.subplots(figsize=(8,4))
    c = ax.pcolormesh(zs, rs, mag.T*1000, shading='auto')
    fig.colorbar(c, ax=ax, label='|B| (mT)')
    ax.set(xlabel='z (mm)', ylabel='r (mm)', title=label)
    fig.tight_layout(); fig.savefig(target, dpi=160); plt.close(fig)


PROGRESS_FIELDS = ['evaluations', 'evaluation_index', 'best_H_mm', 'best_f1']


def append_progress(path, row):
    path = Path(path)
    with path.open('a', newline='', encoding='utf-8-sig') as f:
        writer = csv.DictWriter(f, fieldnames=PROGRESS_FIELDS)
        if f.tell() == 0:
            writer.writeheader()
        writer.writerow(row)


def save_convergence(path, history):
    with Path(path).with_suffix('.csv').open('w', newline='', encoding='utf-8-sig') as f:
        writer = csv.DictWriter(f, fieldnames=PROGRESS_FIELDS)
        writer.writeheader()
        writer.writerows(history)
    fig, ax = plt.subplots()
    ax.plot([row['evaluations'] for row in history],
            [row['best_H_mm'] if row['best_H_mm'] is not None else np.nan for row in history])
    ax.set(xlabel='Completed geometries', ylabel='Best feasible H (mm)',
           title='Complete-grid enumeration progress')
    ax.grid(alpha=.3)
    fig.tight_layout()
    fig.savefig(path, dpi=160)
    plt.close(fig)


def save_de_convergence(path, history):
    """Per-generation curves, separate from evaluation_progress.csv."""
    fields = ['search', 'generation', 'evaluations', 'best_H_mm', 'best_f1']
    with Path(path).with_suffix('.csv').open('w', newline='', encoding='utf-8-sig') as f:
        writer = csv.DictWriter(f, fieldnames=fields)
        writer.writeheader()
        writer.writerows(history)
    fig, ax = plt.subplots()
    for search in sorted({row['search'] for row in history}):
        rows = [row for row in history if row['search'] == search]
        ax.plot([row['generation'] for row in rows],
                [row['best_H_mm'] if row['best_H_mm'] is not None else np.nan for row in rows],
                label=f'Search {search}')
    ax.set(xlabel='Generation', ylabel='Best feasible H (mm)', title='DE feasible convergence')
    if history:
        ax.legend()
    ax.grid(alpha=.3)
    fig.tight_layout()
    fig.savefig(path, dpi=160)
    plt.close(fig)

# Contributor: Codex (supplement packaging), 2026-12-07 12:20 +0800
# 2026-12-07 12:20 +08:00 | Yinjian Zhao | supplement packaging (Codex-assisted)
# 2026-12-09 15:09 +08:00 | Yinjian Zhao | contribution record update (Codex-assisted)
# 2026-12-09 15:24 +08:00 | Yinjian Zhao | record original authorship (Codex-assisted)
