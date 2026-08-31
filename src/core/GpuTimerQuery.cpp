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

#include "core/GpuTimerQuery.h"

#ifdef WIN32
#include <Windows.h>
#elif defined(LINUX) || defined(__linux__)
#include <unistd.h>
#endif

GpuTimerQuery::GpuTimerQuery() : timeQueryObject(0), timeElapsed(0) {
    glGenQueries(1, &this->timeQueryObject);
}

GpuTimerQuery::~GpuTimerQuery() {
    if (this->timeQueryObject != 0) {
        glDeleteQueries(1, &this->timeQueryObject);
        this->timeQueryObject = 0;
    }
}

GpuTimerQuery::GpuTimerQuery(GpuTimerQuery& /*other*/) : timeQueryObject(0), timeElapsed(0) {}

void GpuTimerQuery::beginQuery() {
    glBeginQuery(GL_TIME_ELAPSED, this->timeQueryObject);
}

void GpuTimerQuery::endQuery() {
    glEndQuery(GL_TIME_ELAPSED);
}

bool GpuTimerQuery::isResultAvailable() {
    GLint available = GL_FALSE;
    glGetQueryObjectiv(this->timeQueryObject, GL_QUERY_RESULT_AVAILABLE, &available);
    return (available == GL_TRUE);
}

GLuint64 GpuTimerQuery::getElapsedTime() {
    glGetQueryObjectui64v(this->timeQueryObject, GL_QUERY_RESULT, &this->timeElapsed);
    return this->timeElapsed;
}

GLuint64 GpuTimerQuery::getElapsedTimeWaiting(unsigned int waitTime) {
    GLint available = GL_FALSE;
    do {
        glGetQueryObjectiv(this->timeQueryObject, GL_QUERY_RESULT_AVAILABLE, &available);
        if (available == GL_TRUE) break;
#if defined(WIN32)
        Sleep(static_cast<DWORD>(waitTime));
#elif defined(LINUX) || defined(__linux__)
        usleep(static_cast<useconds_t>(waitTime) * 1000);
#endif
    } while (true);
    return this->getElapsedTime();
}
