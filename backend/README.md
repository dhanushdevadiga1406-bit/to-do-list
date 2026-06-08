# Backend (C++)

Build with a C++17 compiler. Example (PowerShell / g++):

```powershell
g++ -std=c++17 main.cpp -o todolist.exe
./todolist.exe
```

The server listens on port 8080 and exposes:
- `GET /todos` — list todos
- `POST /todos` — add todo, body `{ "text": "..." }`
- `PUT /todos/{id}` — update, body can include `text` and/or `done` (boolean)
- `DELETE /todos/{id}` — delete todo

Data is persisted to `todos.db` in the backend folder.
