FROM ubuntu:24.04

# Flags used by gcc2 and valgrind2 (LDLIBS goes after the sources: the linker needs that order).
# -ffunction-sections/-fdata-sections put every function in its own section, so --gc-sections can drop the unused ones.
ENV WARNINGS="-std=c99 -Wall -Wconversion -Wtype-limits -Werror -pedantic"
ENV CFLAGS="${WARNINGS} -ffunction-sections -fdata-sections -O2 -no-pie -g"
ENV LDFLAGS="-Wl,--gc-sections"
# gcc2 --release: LTO optimizes the program and the library as a whole; -s removes symbols and debug info
ENV CFLAGS_RELEASE="${WARNINGS} -ffunction-sections -fdata-sections -O2 -flto -DNDEBUG -no-pie"
ENV LDFLAGS_RELEASE="-Wl,--gc-sections -Wl,-O1 -Wl,--as-needed -s"
ENV LDLIBS="-lm"
ENV VFLAGS="--leak-check=full --track-origins=yes --show-reachable=yes --error-exitcode=2 --show-leak-kinds=all --trace-children=yes"

RUN apt-get update \
    && apt-get install -y --no-install-recommends bash build-essential gdb valgrind micro curl ca-certificates \
    && rm -rf /var/lib/apt/lists/*

# Same name/UID/GID as the host user: files created in the home folder are not owned by root
ARG USER_NAME=dev
ARG USER_ID=1000
ARG GROUP_ID=1000
RUN (userdel -r ubuntu 2>/dev/null || true) \
    && groupadd -o -g "${GROUP_ID}" "${USER_NAME}" \
    && useradd -o -m -u "${USER_ID}" -g "${GROUP_ID}" -s /bin/bash "${USER_NAME}" \
    # user/ is mounted over the home folder and hides its .bashrc: fall back to the default one
    && echo '[ -f ~/.bashrc ] || . /etc/skel/.bashrc' >> /etc/bash.bashrc

COPY --chmod=755 gcc2 valgrind2 /usr/local/bin/

USER ${USER_NAME}
WORKDIR /home/${USER_NAME}

CMD ["/bin/bash"]
