#include "CameraScene.h"

CameraScene::CameraScene() : EngineEntity()
{
}

void CameraScene::init() { ; }

void CameraScene::start() {
	EngineEntity::start();

	//_perspective_camera.setAspectRatio(
	//	static_cast<float>(DefaultConf::render_window->getWidth()) /
	//	static_cast<float>(DefaultConf::render_window->getHeight())
	//);

	//_perspective_camera.setFOVY(glm::radians(90.0f));
	//_perspective_camera.setNear(0.1f);
	//_perspective_camera.setFar(100.0f);
	//_perspective_camera.setEye(glm::vec3(0, 0, 0));
	//_perspective_camera.setCenter(glm::vec3(0, 0, 1));
}

void CameraScene::update() {
	EngineEntity::update();

	if (!_is_interactive) {
		return;
	}

	SDL_Event* event = DefaultConf::event;
	glm::vec3 cam_pos = _camera->getPositionLocale();
	
	if (event->type == SDL_MOUSEBUTTONDOWN || event->type == SDL_MOUSEBUTTONUP) {
		_is_middle_clicked = (event->button.button == SDL_BUTTON_MIDDLE) && (event->button.state == SDL_PRESSED);
		_is_right_clicked = (event->button.button == SDL_BUTTON_RIGHT) && (event->button.state == SDL_PRESSED);
	}

	// Translating the camera verticaly and horizontaly
	if (_is_middle_clicked) {
		if (!_was_middle_clicked) {
			_middle_prev_mouse.x = event->button.x;
			_middle_prev_mouse.y = event->button.y;
			_was_middle_clicked = true;
		}
		if (event->button.x != 0 && event->button.y != 0) {
			glm::vec3 dir = glm::vec3(
				event->button.x - _middle_prev_mouse.x,
				_middle_prev_mouse.y - event->button.y,
				0
			);

			if (dir.x != 0 && dir.y != 0) {
				dir = glm::normalize(dir);
				//dir = _perspective_camera.getRotate() * glm::vec4(dir, 1);

				_camera->setPositionLocaleUpdateChildren(
					cam_pos - dir * 0.001f
				);
			}
		}
	}
	else {
		_was_middle_clicked = false;
	}

	// Rotating the camera
	if (_is_right_clicked) {
		if (!_was_right_clicked) {
			_right_prev_mouse.x = event->button.x;
			_right_prev_mouse.y = event->button.y;
			_was_right_clicked = true;
		}

		if (event->button.x != 0 && event->button.y != 0) {
			glm::vec3 dir = glm::vec3(
				_right_prev_mouse.x - event->button.x,
				_right_prev_mouse.y - event->button.y,
				0
			);

			glm::vec3 cam_rot = _camera->getRotationLocale();

			const float speed = 0.001f;
			
			if (dir.x != 0 && dir.y != 0) {
				dir = glm::normalize(dir);
				_camera->setRotationLocaleUpdateChildren(cam_rot.x + dir.y * speed, cam_rot.y - dir.x * speed, 0);
			}
		}
	}
	else {
		_was_right_clicked = false;
	}

	// Translating camera forward and backward with mouse wheel
	if (event->type == SDL_MOUSEWHEEL) {
		glm::vec3 eye = _camera->getEye();
		glm::vec3 center = _camera->getCenter();
		glm::vec3 dir = glm::normalize(center - eye);
		const float wheel_speed = 0.5f;

		if (event->wheel.y > 0) {
			_camera->setPositionLocaleUpdateChildren(cam_pos - dir * wheel_speed);
		}
		else if (event->wheel.y < 0) {
			_camera->setPositionLocaleUpdateChildren(cam_pos + dir * wheel_speed);
		}
	}
}

void CameraScene::close() { 
	EngineEntity::close();
}

void CameraScene::setInteractive(bool is_interactive) {
	_is_interactive = is_interactive;
	_is_middle_clicked = _was_middle_clicked = false;
	_is_right_clicked = _was_right_clicked = false;
}

bool CameraScene::isInteractive() const {
	return _is_interactive;
}

void CameraScene::setCamera(Camera* camera) {
	_camera = camera;
}

const Camera& CameraScene::camera() const {
	return *_camera;
}

Camera& CameraScene::camera() {
	return *_camera;
}

glm::mat4 CameraScene::getProjection() {
	return _camera->getProjection();
}

glm::mat4 CameraScene::getMVPC() {
	return _camera->getMVPC();
}

glm::mat4 CameraScene::getMVP() {
	//glm::mat4 clip = _camera->getClip();
	//glm::mat4 projection = _camera->getProjection();
	//glm::mat4 view = _camera->getView();
	//glm::mat4 translate = _camera->getTranslate();
	//glm::mat4 rotate = _camera->getRotate();
	//glm::mat4 scale = _camera->getScale();

	//glm::mat4 mvp = clip * projection * view * translate * rotate * scale;
	
	//return mvp;
	return _camera->getMVP();
}