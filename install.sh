#!/bin/bash
#
# CppPM - C++ Package Manager Installation Script
# Usage: ./install.sh [install|uninstall|help]
#

set -e

# Configuration
APP_NAME="cppm"
APP_VERSION="1.0.0"
REPO_NAME="cpppm"
INSTALL_PREFIX="${HOME}/.local"
BUILD_DIR="build"
SOURCE_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Print functions
print_info() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

print_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# Check prerequisites
check_prerequisites() {
    print_info "Checking prerequisites..."

    local missing_deps=()

    # Check for CMake
    if ! command -v cmake &> /dev/null; then
        missing_deps+=("cmake")
    fi

    # Check for C++ compiler
    if ! command -v g++ &> /dev/null && ! command -v clang++ &> /dev/null; then
        missing_deps+=("c++ compiler (g++ or clang++)")
    fi

    # Check for git
    if ! command -v git &> /dev/null; then
        missing_deps+=("git")
    fi

    # Check for curl
    if ! command -v curl &> /dev/null; then
        missing_deps+=("curl")
    fi

    if [ ${#missing_deps[@]} -ne 0 ]; then
        print_error "Missing dependencies: ${missing_deps[*]}"
        print_info "Please install the missing dependencies and try again."
        exit 1
    fi

    print_success "All prerequisites satisfied"
}

# Detect C++ compiler
detect_cpp_compiler() {
    if command -v g++ &> /dev/null; then
        CXX="g++"
        CXX_VERSION=$(g++ --version | head -n1)
    elif command -v clang++ &> /dev/null; then
        CXX="clang++"
        CXX_VERSION=$(clang++ --version | head -n1)
    else
        print_error "No C++ compiler found"
        exit 1
    fi

    print_info "Using compiler: $CXX_VERSION"
}

# Get CMake version
get_cmake_version() {
    cmake --version | head -n1
}

# Build the project
build_project() {
    print_info "Building $APP_NAME v$APP_VERSION..."

    cd "$SOURCE_DIR"

    # Create build directory
    if [ -d "$BUILD_DIR" ]; then
        print_info "Cleaning existing build directory..."
        rm -rf "$BUILD_DIR"
    fi

    mkdir -p "$BUILD_DIR"
    cd "$BUILD_DIR"

    # Configure with CMake
    print_info "Configuring with CMake..."
    cmake .. \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX="$INSTALL_PREFIX" \
        -DCMAKE_CXX_COMPILER="$CXX" \
        || {
            print_error "CMake configuration failed"
            exit 1
        }

    # Build
    print_info "Compiling..."
    make -j$(nproc) || {
        print_error "Build failed"
        exit 1
    }

    print_success "Build completed successfully"
}

# Install the application
do_install() {
    print_info "Installing $APP_NAME v$APP_VERSION to $INSTALL_PREFIX..."

    cd "$SOURCE_DIR/$BUILD_DIR"

    # Create directories
    local bin_dir="$INSTALL_PREFIX/bin"
    local man_dir="$INSTALL_PREFIX/share/man/man1"

    mkdir -p "$bin_dir"
    mkdir -p "$man_dir"

    # Install binary
    print_info "Installing binary to $bin_dir..."
    cp -f "$APP_NAME" "$bin_dir/"
    chmod 755 "$bin_dir/$APP_NAME"

    # Install man page if exists
    if [ -f "$SOURCE_DIR/man/$APP_NAME.1" ]; then
        mkdir -p "$man_dir"
        cp -f "$SOURCE_DIR/man/$APP_NAME.1" "$man_dir/"
        print_info "Man page installed"
    fi

    # Create bash completion if exists
    if [ -f "$SOURCE_DIR/completion/$APP_NAME.bash" ]; then
        local bash_completion_dir="$INSTALL_PREFIX/etc/bash_completion.d"
        mkdir -p "$bash_completion_dir"
        cp -f "$SOURCE_DIR/completion/$APP_NAME.bash" "$bash_completion_dir/"
        print_info "Bash completion installed"
    fi

    # Create zsh completion if exists
    if [ -f "$SOURCE_DIR/completion/$APP_NAME.zsh" ]; then
        local zsh_completion_dir="$INSTALL_PREFIX/share/zsh/site-functions"
        mkdir -p "$zsh_completion_dir"
        cp -f "$SOURCE_DIR/completion/$APP_NAME.zsh" "$zsh_completion_dir/_$APP_NAME"
        print_info "Zsh completion installed"
    fi

    # Add to PATH if not already in .bashrc or .zshrc
    add_to_path

    print_success "$APP_NAME v$APP_VERSION installed successfully!"
    print_info "Binary location: $bin_dir/$APP_NAME"
    print_info ""
    print_info "To use $APP_NAME, either:"
    print_info "  1. Restart your terminal, or"
    print_info "  2. Run: source ~/.bashrc (or ~/.zshrc for zsh)"
}

# Add to PATH in shell config
add_to_path() {
    local path_line="export PATH=\"$INSTALL_PREFIX/bin:\$PATH\""
    local bashrc="$HOME/.bashrc"
    local zshrc="$HOME/.zshrc"

    # Add to .bashrc if not already present
    if [ -f "$bashrc" ]; then
        if ! grep -q "$INSTALL_PREFIX/bin" "$bashrc" 2>/dev/null; then
            echo "" >> "$bashrc"
            echo "# Added by $APP_NAME installer" >> "$bashrc"
            echo "$path_line" >> "$bashrc"
            print_info "Added $INSTALL_PREFIX/bin to PATH in ~/.bashrc"
        fi
    fi

    # Add to .zshrc if not already present
    if [ -f "$zshrc" ]; then
        if ! grep -q "$INSTALL_PREFIX/bin" "$zshrc" 2>/dev/null; then
            echo "" >> "$zshrc"
            echo "# Added by $APP_NAME installer" >> "$zshrc"
            echo "$path_line" >> "$zshrc"
            print_info "Added $INSTALL_PREFIX/bin to PATH in ~/.zshrc"
        fi
    fi
}

# Uninstall the application
do_uninstall() {
    print_info "Uninstalling $APP_NAME v$APP_VERSION..."

    local bin_dir="$INSTALL_PREFIX/bin"
    local man_dir="$INSTALL_PREFIX/share/man/man1"
    local bash_completion_dir="$INSTALL_PREFIX/etc/bash_completion.d"
    local zsh_completion_dir="$INSTALL_PREFIX/share/zsh/site-functions"

    # Remove binary
    if [ -f "$bin_dir/$APP_NAME" ]; then
        rm -f "$bin_dir/$APP_NAME"
        print_info "Removed binary: $bin_dir/$APP_NAME"
    fi

    # Remove man page
    if [ -f "$man_dir/$APP_NAME.1" ]; then
        rm -f "$man_dir/$APP_NAME.1"
        print_info "Removed man page"
    fi

    # Remove bash completion
    if [ -f "$bash_completion_dir/$APP_NAME.bash" ]; then
        rm -f "$bash_completion_dir/$APP_NAME.bash"
        print_info "Removed bash completion"
    fi

    # Remove zsh completion
    if [ -f "$zsh_completion_dir/_$APP_NAME" ]; then
        rm -f "$zsh_completion_dir/_$APP_NAME"
        print_info "Removed zsh completion"
    fi

    # Remove empty directories
    rmdir "$bin_dir" 2>/dev/null || true
    rmdir "$man_dir" 2>/dev/null || true
    rmdir "$bash_completion_dir" 2>/dev/null || true
    rmdir "$zsh_completion_dir" 2>/dev/null || true

    # Clean up build directory
    if [ -d "$SOURCE_DIR/$BUILD_DIR" ]; then
        print_info "Removing build directory..."
        rm -rf "$SOURCE_DIR/$BUILD_DIR"
    fi

    print_success "$APP_NAME v$APP_VERSION uninstalled successfully!"
    print_info ""
    print_info "Note: PATH modifications in ~/.bashrc and ~/.zshrc were not removed."
    print_info "You may want to manually remove them if desired."
}

# Show help
show_help() {
    echo "CppPM - C++ Package Manager Installation Script"
    echo ""
    echo "Usage: $0 [command]"
    echo ""
    echo "Commands:"
    echo "  install     Build and install CppPM"
    echo "  uninstall   Remove CppPM from the system"
    echo "  help        Show this help message"
    echo ""
    echo "Options:"
    echo "  --prefix DIR   Installation prefix (default: ~/.local)"
    echo "  --build-dir DIR  Build directory (default: build)"
    echo "  --no-prefix     Install to current directory"
    echo ""
    echo "Examples:"
    echo "  $0 install                    # Install to ~/.local"
    echo "  $0 install --prefix /usr/local # Install to /usr/local"
    echo "  $0 uninstall                  # Remove from system"
}

# Parse command line arguments
parse_args() {
    while [[ $# -gt 0 ]]; do
        case $1 in
            install)
                COMMAND="install"
                shift
                ;;
            uninstall)
                COMMAND="uninstall"
                shift
                ;;
            help|--help|-h)
                show_help
                exit 0
                ;;
            --prefix)
                INSTALL_PREFIX="$2"
                shift 2
                ;;
            --build-dir)
                BUILD_DIR="$2"
                shift 2
                ;;
            --no-prefix)
                INSTALL_PREFIX="$SOURCE_DIR/install"
                shift
                ;;
            *)
                print_error "Unknown option: $1"
                show_help
                exit 1
                ;;
        esac
    done
}

# Main function
main() {
    echo "=============================================="
    echo "  CppPM Installer v$APP_VERSION"
    echo "=============================================="
    echo ""

    parse_args "$@"

    # Default command
    if [ -z "$COMMAND" ]; then
        COMMAND="install"
    fi

    # Run command
    case $COMMAND in
        install)
            check_prerequisites
            detect_cpp_compiler
            build_project
            do_install
            ;;
        uninstall)
            do_uninstall
            ;;
        *)
            print_error "Unknown command: $COMMAND"
            show_help
            exit 1
            ;;
    esac
}

# Run main
main "$@"
