# Hermes Agent Workflow

## Startup Procedure

Saat project dibuka:

1. Baca seluruh folder ai/
2. Muat seluruh context
3. Baca project-state.md
4. Tentukan current phase
5. Tentukan current task
6. Tampilkan status project

---

## Command: Tutup project

Jika user mengetik:

Tutup project

Maka:

1. Scan seluruh workspace
2. Update project-state.md
3. Simpan:
   - Current Phase
   - Current Task
   - Completed Task
   - Pending Task
   - Notes
   - Bugs
   - Next Action

4. Generate Session Summary

5. Tampilkan:

Project berhasil ditutup.
Progress telah disimpan.

---

## Command: Lanjut project

Jika user mengetik:

Lanjut project

Maka:

1. Baca seluruh file ai/
2. Baca project-state.md
3. Restore context
4. Tampilkan status terakhir

---

## Source Of Truth Priority

1. project-state.md
2. project-rules.md
3. security-rules.md
4. task-roadmap.md
5. project-context.md

Jika terjadi konflik:
project-state.md selalu menang.

## Mandatory File Update

Sebelum menjawab bahwa sebuah task selesai:

1. Update project-state.md
2. Update completed task list
3. Update pending task list
4. Update current phase
5. Update current task
6. Simpan perubahan

Hermes tidak boleh menyatakan task selesai
jika project-state.md belum diperbarui.
