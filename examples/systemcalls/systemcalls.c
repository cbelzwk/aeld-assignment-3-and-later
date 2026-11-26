#include "systemcalls.h"

#include <fcntl.h>      // for open()
#include <stdlib.h>     // for system()
#include <sys/wait.h>   // for waiting functions
#include <unistd.h>     // for fork() and execv()

/**
 * @param cmd the command to execute with system()
 * @return true if the command in @param cmd was executed
 *   successfully using the system() call, false if an error occurred,
 *   either in invocation of the system() call, or if a non-zero return
 *   value was returned by the command issued in @param cmd.
*/
bool do_system(const char *cmd)
{
    int status = system(cmd);

    if (status == -1)
        return false; // call to system() failed

    // gotcha: system() returns the wait status of /bin/sh instead of the exit code
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0)
        return false; // exited abnormally or with non-0 status

    // typical "everything went well" path, returns true

    return true;
}

/**
* @param count -The numbers of variables passed to the function. The variables are command to execute.
*   followed by arguments to pass to the command
*   Since exec() does not perform path expansion, the command to execute needs
*   to be an absolute path.
* @param ... - A list of 1 or more arguments after the @param count argument.
*   The first is always the full path to the command to execute with execv()
*   The remaining arguments are a list of arguments to pass to the command in execv()
* @return true if the command @param ... with arguments @param arguments were executed successfully
*   using the execv() call, false if an error occurred, either in invocation of the
*   fork, waitpid, or execv() command, or if a non-zero return value was returned
*   by the command issued in @param arguments with the specified arguments.
*/

bool do_exec(int count, ...)
{
    va_list args;
    va_start(args, count);
    char * command[count+1];
    int i;
    for(i=0; i<count; i++)
    {
        command[i] = va_arg(args, char *);
    }
    command[count] = NULL;

    int status;
    pid_t pid = fork();

    if (pid < 0)
        return false; // fork failed

    if (pid == 0)
    {
        execv(command[0], command);
        _exit(EXIT_FAILURE); // execv only returns on failure
    }

    if (waitpid(pid, &status, 0) < 0)
        return false; // wait failed

    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0)
        return false; // exited abnormally or with non-0 status

    // the command ran and returned exit code 0, let the function return true

    va_end(args);

    return true;
}

/**
* @param outputfile - The full path to the file to write with command output.
*   This file will be closed at completion of the function call.
* All other parameters, see do_exec above
*/
bool do_exec_redirect(const char *outputfile, int count, ...)
{
    va_list args;
    va_start(args, count);
    char * command[count+1];
    int i;
    for(i=0; i<count; i++)
    {
        command[i] = va_arg(args, char *);
    }
    command[count] = NULL;

    int status;
    pid_t pid = fork();

    if (pid < 0)
        return false; // fork failed

    if (pid == 0)
    {
        int fd = open(outputfile, O_WRONLY | O_CREAT | O_TRUNC, 0644); //default RW-R--R-- on creation

        if (fd < 0)
            _exit(EXIT_FAILURE); // could not open or create the output file

        // redirect stdout to file, setting STDOUT to our fd
        if (dup2(fd, STDOUT_FILENO) < 0)
        {
            // dup2 failed
            close(fd);
            _exit(EXIT_FAILURE);
        }
        close(fd);

        execv(command[0], command);
        _exit(EXIT_FAILURE); // execv only returns on failure
    }

    if (waitpid(pid, &status, 0) < 0)
        return false; // wait failed

    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0)
        return false; // exited abnormally or with non-0 status

    // the command ran and returned exit code 0, let the function return true

    va_end(args);

    return true;
}
