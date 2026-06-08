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
FRONTEND(HTML+CSS and JAVASCRIPT)

This workspace contains a minimal todo list example with a separate C++ backend and a static frontend.

Structure:
- `backend/` — C++ HTTP server (single-file) listening on port 8080
- `frontend/` — static `index.html`, `style.css`, `app.js`

Build & run backend (Windows / PowerShell with g++):

```powershell
g++ -std=c++17 backend/main.cpp -o backend/todolist.exe
.
backend\todolist.exe
```

Run frontend:
- Open `frontend/index.html` in a browser, or
- Serve it with Python (recommended) from repo root:

```powershell
python -m http.server 5500 --directory frontend
# then open http://localhost:5500
```

The frontend uses `http://localhost:8080/todos` for the API.
