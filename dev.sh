#!/usr/bin/env bash

set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PID_DIR="$(mktemp -d)"

FRONTEND_PORT="${FRONTEND_PORT:-5000}"
API_PORT="${API_PORT:-8000}"
SYSTEM_SERVICE_PORT="${SYSTEM_SERVICE_PORT:-8081}" # do not change. hardcoded in system-service
SCORING_SERVICE_PORT="${SCORING_SERVICE_PORT:-8082}"


# Cleanup background processes
cleanup() {
    echo "Stopping components..."

    for file in "$PID_DIR"/*.pid; do
        [[ -f "$file" ]] || continue

        read -r pid < "$file" || continue

        kill -TERM -- "-$pid" 2>/dev/null || true
    done

    rm -rf "$PID_DIR"
}

trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM


# Start a component in a separate terminal
start_in_terminal() {
    local name="$1"
    local working_dir="$2"
    shift 2

    local pid_file="$PID_DIR/$name.pid"

    local -a cmd=(
        setsid --fork --wait bash -c '
            cd "$2" || exit 1
            echo "$$" > "$1" || exit 1
            shift 2
            exec "$@"
        ' bash "$pid_file" "$working_dir" "$@"
    )


    if command -v gnome-terminal &>/dev/null; then
        gnome-terminal --title="$name" -- "${cmd[@]}" &

    elif command -v konsole &>/dev/null; then
        konsole -p "tabtitle=$name" -e "${cmd[@]}" &

    elif command -v xfce4-terminal &>/dev/null; then
        xfce4-terminal --title="$name" -x "${cmd[@]}" &

    elif command -v xterm &>/dev/null; then
        xterm -T "$name" -e "${cmd[@]}" &

    else
        echo "No terminal found - starting $name in background."
        "${cmd[@]}" &
    fi
    # Wait until the process group ID is available
    for ((i = 0; i < 50; i++)); do
        [[ -s "$pid_file" ]] && return 0
        sleep 0.1
    done

    echo "Failed to start $name" >&2
    return 1
}


# Start Python Scoring Service on port 8082
start_scoring_service() {
    echo "Starting CR-DSS | Scoring Service | Port $SCORING_SERVICE_PORT..."

    start_in_terminal \
        "CR-DSS | Scoring Service" \
        "$ROOT_DIR/services/scoring-service" \
        bash -c '
            source .venv/bin/activate
            export PYTHONPATH=src
            exec uvicorn main:app --port "$1" --reload
        ' bash "$SCORING_SERVICE_PORT"
}

# Build and start System-Service on port 8081
start_system_service() {
    echo "Building System Service..."

    (
        cd "$ROOT_DIR/services/system-service"

        g++ -Wall -Wextra -Wpedantic \
            core/Server.cpp \
            core/network/SocketIO.cpp \
            core/http/Request.cpp \
            core/http/Response.cpp \
            core/http/Router.cpp \
            main.cpp \
            src/routes.cpp \
            -o system-service
    )


    echo "Starting CR-DSS | System Service | Port $SYSTEM_SERVICE_PORT..."

    start_in_terminal \
        "CR-DSS | System Service" \
        "$ROOT_DIR/services/system-service" \
        ./system-service

    SYSTEM_SERVICE_WATCH_PID=$!
}


# Start PHP API development server on port 8000
start_api_server() {

    echo "Starting CR-DSS | API | Port $API_PORT..."

    start_in_terminal \
        "CR-DSS | API" \
        "$ROOT_DIR/api" \
        php -S localhost:$API_PORT -t public

    API_WATCH_PID=$!
}


# Start frontend development server
start_frontend() {

    echo "Starting CR-DSS | Frontend | Port $FRONTEND_PORT..."
    
    start_in_terminal \
        "CR-DSS | Frontend" \
        "$ROOT_DIR" \
        bash -c '
            # Start TypeScript compiler
            (
                cd frontend
                exec npm run watch
            ) &

            WATCH_PID=$!

            # Stop compiler when BrowserSync exits
            trap "kill $WATCH_PID 2>/dev/null || true" EXIT

            # Start BrowserSync
            ./frontend/node_modules/.bin/browser-sync start \
                --server . \
                --files \
                    "frontend/dist/**/*.js" \
                    "frontend/**/*.html" \
                    "frontend/styles/**/*.css" \
                --startPath "/frontend/" \
                --port "$1" \
                --logLevel debug
        ' bash "$FRONTEND_PORT"

    FRONTEND_WATCH_PID=$!
}



# Start
start_system_service
start_scoring_service
start_api_server
start_frontend


echo 
echo "All Components launched."
read -r -p "Press ENTER to stop the development environment..."