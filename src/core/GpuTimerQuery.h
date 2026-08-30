/**********************************************************************\
* AUTHOR : HILLAIRE Sébastien
*
* MAIL   : hillaire_sebastien@yahoo.fr
* SITE   : sebastien.hillaire.free.fr
*
*	You are free to totally or partially use this file/code.
* If you do, please credit me in your software or demo and leave this
* note.
*	Share your work and your ideas as much as possible!
\*********************************************************************/

#ifndef OGLTOOLS_GPUTIMERQUERY
#define OGLTOOLS_GPUTIMERQUERY

#ifdef __linux__
#include <GL/glew.h>

#include <GL/glut.h>
#else
#include <glew/glew.h>

#include <glut/glut.h>
#endif

/**
 *	Implementation of a class encapsulating OpenGL timer queries (GL_TIME_ELAPSED).
 */
class GpuTimerQuery {
   public:
    /**
     *	Default constructor
     * !!! Only create a GpuTimerQuery object once a OpenGL context exists !!!
     */
    GpuTimerQuery();

    /**
     * Default destructor
     */
    ~GpuTimerQuery();

    void beginQuery();
    void endQuery();

    bool isResultAvailable();
    /**
     * @return: rendering time in nanoseconds
     */
    GLuint64 getElapsedTime();
    /**
     * @param waitTime : wait time in ms
     * @return: rendering time in nanoseconds (millisecond = nanosecond / 1000000)
     */
    GLuint64 getElapsedTimeWaiting(unsigned int waitTime = 5);

   private:
    GpuTimerQuery(GpuTimerQuery&);

    GLuint timeQueryObject;
    GLuint64 timeElapsed;
};

#endif
