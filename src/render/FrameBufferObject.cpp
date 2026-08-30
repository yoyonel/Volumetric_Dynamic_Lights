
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

#include "render/FrameBufferObject.h"

#include "render/TextureManager/ImageBMP.h"

static bool CheckFramebufferStatus(const GLuint fbo) {
    GLenum status;
    bool ret = false;

    glBindFramebuffer(GL_FRAMEBUFFER, fbo);

    status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    switch (status) {
        case GL_FRAMEBUFFER_COMPLETE:
            printf("Frame Buffer Created");
            ret = true;
            break;
        case GL_FRAMEBUFFER_UNSUPPORTED:
            printf("Unsupported framebuffer format");
            break;
        case GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT:
            printf("Framebuffer incomplete, missing attachment");
            break;
        case GL_FRAMEBUFFER_INCOMPLETE_DRAW_BUFFER:
            printf("Framebuffer incomplete, missing draw buffer");
            break;
        case GL_FRAMEBUFFER_INCOMPLETE_READ_BUFFER:
            printf("Framebuffer incomplete, missing read buffer");
            break;
        default:
            printf("Framebuffer incomplete, UNKNOWN ERROR");
            assert(0);
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    return ret;
}

//////////////////////////////////////////////////////////////////////////////////

FrameBufferObject::FrameBufferObject(unsigned int width, unsigned int height, unsigned int nbColorBuffer,
                                     const unsigned int* colorBufferInternalFormat,
                                     const unsigned int* colorBufferSWRAP, const unsigned int* colorBufferTWRAP,
                                     const unsigned int* colorBufferMinFiltering,
                                     const unsigned int* colorBufferMagFiltering, FBO_DepthBufferType depthBufferType,
                                     const unsigned int depthBufferMinFiltering,
                                     const unsigned int depthBufferMagFiltering, const unsigned int depthBufferSWRAP,
                                     const unsigned int depthBufferTWRAP, bool depthTextureCompareToR) {
    this->width = width;
    this->height = height;
    this->nbColorAttachement = nbColorBuffer;
    if (this->nbColorAttachement > FrameBufferObject::getMaxColorAttachments())
        this->nbColorAttachement = FrameBufferObject::getMaxColorAttachments();

    /////////////////INITIALIZATION/////////////////

    // color render buffer
    if (this->nbColorAttachement > 0) {
        this->colorTextures = new GLuint[this->nbColorAttachement];
        this->colorMinificationFiltering = new GLuint[this->nbColorAttachement];
        for (int i = 0; i < this->nbColorAttachement; i++) {
            glGenTextures(1, &this->colorTextures[i]);
            glBindTexture(GL_TEXTURE_2D, this->colorTextures[i]);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, colorBufferMinFiltering[i]);
            this->colorMinificationFiltering[i] = colorBufferMinFiltering[i];
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, colorBufferMagFiltering[i]);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, colorBufferSWRAP[i]);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, colorBufferTWRAP[i]);
            glTexImage2D(GL_TEXTURE_2D, 0, colorBufferInternalFormat[i], width, height, 0, GL_RGB, GL_FLOAT, nullptr);

            if (this->colorMinificationFiltering[i] == GL_NEAREST_MIPMAP_NEAREST ||
                this->colorMinificationFiltering[i] == GL_LINEAR_MIPMAP_NEAREST ||
                this->colorMinificationFiltering[i] == GL_NEAREST_MIPMAP_LINEAR ||
                this->colorMinificationFiltering[i] == GL_LINEAR_MIPMAP_LINEAR) {
                glGenerateMipmapEXT(GL_TEXTURE_2D);
            }
        }
    }

    // depth render buffer
    this->depthType = depthBufferType;
    if (this->depthType != FBO_DepthBufferType_NONE) {
        switch (this->depthType) {
            case FBO_DepthBufferType_TEXTURE:
                glGenTextures(1, &this->depthID);
                glBindTexture(GL_TEXTURE_2D, this->depthID);
                this->depthMinificationFiltering = depthBufferMinFiltering;
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, depthBufferMinFiltering);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, depthBufferMagFiltering);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, depthBufferSWRAP);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, depthBufferTWRAP);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, depthBufferTWRAP);
                if (depthTextureCompareToR)
                    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
                glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, width, height, 0, GL_DEPTH_COMPONENT,
                             GL_UNSIGNED_INT, nullptr);

                if (this->depthMinificationFiltering == GL_NEAREST_MIPMAP_NEAREST ||
                    this->depthMinificationFiltering == GL_LINEAR_MIPMAP_NEAREST ||
                    this->depthMinificationFiltering == GL_NEAREST_MIPMAP_LINEAR ||
                    this->depthMinificationFiltering == GL_LINEAR_MIPMAP_LINEAR) {
                    glGenerateMipmap(GL_TEXTURE_2D);
                }
                break;

            case FBO_DepthBufferType_RENDERTARGET:
            default:
                glGenRenderbuffers(1, &this->depthID);
                glBindRenderbuffer(GL_RENDERBUFFER, this->depthID);
                glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width, height);
                break;
        }
    }

    /////////////////ATTACHEMENT/////////////////
    glGenFramebuffers(1, &this->fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, this->fbo);

    // color render buffer attachement
    if (nbColorBuffer > 0) {
        for (int i = 0; i < this->nbColorAttachement; i++) {
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + i, GL_TEXTURE_2D, this->colorTextures[i], 0);
        }
        glReadBuffer(GL_COLOR_ATTACHMENT0);
        glDrawBuffer(GL_COLOR_ATTACHMENT0);
    } else {
        glReadBuffer(GL_NONE);
        glDrawBuffer(GL_NONE);
    }

    // depth render buffer attachement
    if (this->depthType != FBO_DepthBufferType_NONE) {
        switch (this->depthType) {
            case FBO_DepthBufferType_TEXTURE:
                glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, this->depthID, 0);
                break;

            case FBO_DepthBufferType_RENDERTARGET:
            default:
                glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, this->depthID);
                break;
        }
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    CheckFramebufferStatus(this->fbo);
}

FrameBufferObject::~FrameBufferObject() {
    if (this->fbo) {
        glDeleteFramebuffers(1, &this->fbo);
        this->fbo = 0;
    }
    if (this->nbColorAttachement > 0) {
        if (this->colorTextures) {
            glDeleteTextures(this->nbColorAttachement, this->colorTextures);
            delete[] this->colorTextures;
            this->colorTextures = nullptr;
        }
        if (this->colorMinificationFiltering) {
            delete[] this->colorMinificationFiltering;
            this->colorMinificationFiltering = nullptr;
        }
    }
    if (this->depthType == FBO_DepthBufferType_TEXTURE && this->depthID) {
        glDeleteTextures(1, &this->depthID);
        this->depthID = 0;
    } else if (this->depthType == FBO_DepthBufferType_RENDERTARGET && this->depthID) {
        glDeleteRenderbuffers(1, &this->depthID);
        this->depthID = 0;
    }
}

//////////////////////////////////////////////////////////////////////////////////

GLint FrameBufferObject::getMaxColorAttachments() {
    GLint maxAttach = 0;
    glGetIntegerv(GL_MAX_COLOR_ATTACHMENTS, &maxAttach);
    return maxAttach;
}
GLint FrameBufferObject::getMaxBufferSize() {
    GLint maxSize = 0;
    glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &maxSize);
    return maxSize;
}

GLuint FrameBufferObject::getColorTexture(unsigned int index) const {
    if (this->colorTextures && static_cast<int>(index) < this->nbColorAttachement) {
        return this->colorTextures[index];
    }
    return 0;
}

void FrameBufferObject::enableRenderToColorAndDepth(const unsigned int colorBufferNum) const {
    glBindFramebuffer(GL_FRAMEBUFFER, this->fbo);

    if (this->nbColorAttachement > 0) {
        unsigned int colorBuffer = GL_COLOR_ATTACHMENT0 + colorBufferNum;
        if (static_cast<int>(colorBufferNum) > this->nbColorAttachement) colorBuffer = GL_COLOR_ATTACHMENT0;
        glDrawBuffer(colorBuffer);
    } else {
        glDrawBuffer(GL_NONE);  // for example, in the case of rendering in a depth buffer
    }
}

void FrameBufferObject::enableRenderToColorAndDepth_MRT(const GLuint numBuffers, const GLenum* drawbuffers) const {
    glBindFramebuffer(GL_FRAMEBUFFER, this->fbo);

    // HERE, THERE SHOULD HAVE A TEST OF THE DRAW BUFFERS ID AND NUMBER
    /*for(GLuint i=0; i<numBuffers; i++)
    {
    }*/
    glDrawBuffers(numBuffers, drawbuffers);
}

void FrameBufferObject::disableRenderToColorDepth() {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDrawBuffer(GL_BACK);
    glReadBuffer(GL_BACK);
}

void FrameBufferObject::saveAndSetViewPort() const {
    glPushAttrib(GL_VIEWPORT_BIT);
    glViewport(0, 0, this->width, this->height);
}

void FrameBufferObject::restoreViewPort() const {
    glPopAttrib();
}

void FrameBufferObject::bindColorTexture(const unsigned int colorBufferNum) const {
    if (this->nbColorAttachement > 0 && static_cast<int>(colorBufferNum) < this->nbColorAttachement) {
        glBindTexture(GL_TEXTURE_2D, this->colorTextures[colorBufferNum]);
    } else
        glBindTexture(GL_TEXTURE_2D, 0);
}

void FrameBufferObject::bindDepthTexture() const {
    if (this->depthType == FBO_DepthBufferType_TEXTURE) {
        glBindTexture(GL_TEXTURE_2D, this->depthID);
    } else
        glBindTexture(GL_TEXTURE_2D, 0);
}

void FrameBufferObject::generateColorBufferMipMap(const unsigned int colorBufferNum) const {
    if (this->nbColorAttachement > 0 && static_cast<int>(colorBufferNum) < this->nbColorAttachement) {
        if (this->colorMinificationFiltering[colorBufferNum] == GL_NEAREST ||
            this->colorMinificationFiltering[colorBufferNum] == GL_LINEAR)
            return;  // don't allow to generate mipmap chain for texture that don't support it at the creation

        glBindTexture(GL_TEXTURE_2D, this->colorTextures[colorBufferNum]);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
}

void FrameBufferObject::generateDepthBufferMipMap() const {
    if (this->depthType == FBO_DepthBufferType_TEXTURE) {
        if (this->depthMinificationFiltering == GL_NEAREST || this->depthMinificationFiltering == GL_LINEAR)
            return;  // don't allow to generate mipmap chain for texture that don't support it at the creation

        glBindTexture(GL_TEXTURE_2D, this->depthID);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
}

unsigned int FrameBufferObject::getNumberOfColorAttachement() const {
    return this->nbColorAttachement;
}

FBO_DepthBufferType FrameBufferObject::getDepthBufferType() const {
    return this->depthType;
}

unsigned int FrameBufferObject::getWidth() const {
    return this->width;
}

unsigned int FrameBufferObject::getHeight() const {
    return this->height;
}

void FrameBufferObject::saveToDisk(const unsigned int colorBufferNum, const char* filepath) const {
    if (this->nbColorAttachement > 0 && static_cast<int>(colorBufferNum) < this->nbColorAttachement) {
        ImageBMP::TextureToDisk(filepath, GL_TEXTURE_2D, this->colorTextures[colorBufferNum]);
    }
}