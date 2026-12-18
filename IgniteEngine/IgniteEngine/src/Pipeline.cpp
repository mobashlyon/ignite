#include "Pipeline.h"

#include <algorithm>

Pipeline::Pipeline() :
	_shader{ nullptr },
	_descriptor_set_layout{},
	_descriptor_pool{},
	_descriptor_sets{},
	_pipeline_layout{},
	_pipeline{nullptr}
{
	_shared_count = new int32_t(1);
}

Pipeline::Pipeline(Shader& shader) :
	Pipeline::Pipeline()
{
	_shader = &shader;

	int32_t i = 0;
	for (const auto& dlb_pair : _shader->getDescLayoutBindings()) {
		const std::string& name = dlb_pair.first;
		const VkDescriptorSetLayoutBinding& dslb = dlb_pair.second;

		VkWriteDescriptorSet write{};
		write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		write.pNext = nullptr;
		//write.dstSet = _descriptor_sets[0];
		write.dstBinding = dslb.binding;
		write.dstArrayElement = 0;
		write.descriptorCount = dslb.descriptorCount;
		write.descriptorType = dslb.descriptorType;
		_write_descriptor_sets.push_back(write);
		
		_name_to_write_desc[name] = i++;
	}

	_descriptor_sets.resize(1);

	//createDescriptorSet();
	//createPipelineLayout();
	//create();
}

Pipeline::Pipeline(const Pipeline& pipeline) {
	*this = pipeline;
}

Pipeline::Pipeline(Pipeline&& pipeline) {
	*this = std::move(pipeline);
}

Pipeline::~Pipeline() {
	destroy();
}

Pipeline& Pipeline::operator=(const Pipeline& pipeline) {
	destroy();
	_shader = pipeline._shader;

	_descriptor_set_layout = pipeline._descriptor_set_layout;
	_descriptor_pool = pipeline._descriptor_pool;
	_descriptor_sets = pipeline._descriptor_sets;
	_pipeline_layout = pipeline._pipeline_layout;
	_pipeline = pipeline._pipeline;

	_is_changed = pipeline._is_changed;

	_descriptor_buffer_infos = pipeline._descriptor_buffer_infos;
	_descriptor_image_infos = pipeline._descriptor_image_infos;
	_write_descriptor_sets = pipeline._write_descriptor_sets;
	_name_to_write_desc = pipeline._name_to_write_desc;

	_cbk_to_descriptor_set = pipeline._cbk_to_descriptor_set;

	_push_constants = pipeline._push_constants;

	_shared_count = pipeline._shared_count;
	*_shared_count += 1;

	return *this;
}

Pipeline& Pipeline::operator=(Pipeline&& pipeline) {
	destroy();
	_shader = pipeline._shader;

	_descriptor_set_layout = std::move(pipeline._descriptor_set_layout);
	_descriptor_pool = std::move(pipeline)._descriptor_pool;
	_descriptor_sets = std::move(pipeline._descriptor_sets);
	_pipeline_layout = std::move(pipeline)._pipeline_layout;
	_pipeline = std::move(pipeline)._pipeline;
	pipeline._pipeline = nullptr;

	_is_changed = std::move(pipeline)._is_changed;

	_descriptor_buffer_infos = std::move(pipeline._descriptor_buffer_infos);
	_descriptor_image_infos = std::move(pipeline._descriptor_image_infos);
	_write_descriptor_sets = std::move(pipeline._write_descriptor_sets);
	_name_to_write_desc = std::move(pipeline._name_to_write_desc);

	_cbk_to_descriptor_set = std::move(pipeline)._cbk_to_descriptor_set;

	_push_constants = std::move(pipeline)._push_constants;
	pipeline._push_constants = nullptr;

	_shared_count = std::move(pipeline)._shared_count;
	pipeline._shared_count = nullptr;

	return *this;
}

const VkPipeline& Pipeline::vkObj() const {
	return _pipeline;
}

const VkPipelineLayout& Pipeline::getPipelineLayout() const {
	return _pipeline_layout;
}

const std::vector<VkDescriptorSet>& Pipeline::getDescriptorSets() const {
	return _descriptor_sets;
}

const Shader& Pipeline::getShader() const {
	return *_shader;
}

void Pipeline::create() {
	createDescriptorSetLayout();
	createPipelineLayout();
	createPipeline();
	createDescriptorPool();

	//createDescriptorSet();
}

void Pipeline::destroy() {
	if (!_shared_count) {
		return;
	}

	*_shared_count -= 1;
	if (*_shared_count) {
		return;
	}
	delete _shared_count;

	destroyPipeline();
	destroyDescriptorSet();
	destroyPipelineLayout();
}

void Pipeline::setPushConstants(void* push_constant) {
	_push_constants = push_constant;
}

const void* Pipeline::getPushConstants() const {
	return _push_constants;
}

std::string Pipeline::descriptorStateKey() const {
	// La clé décrit TOUTES les bindings (pas seulement celles modifiées depuis le dernier update()),
	// avec des séparateurs : deux états différents ne peuvent pas partager un descriptor set.
	std::vector<std::pair<int32_t, const std::string*>> bindings;
	bindings.reserve(_name_to_write_desc.size());
	for (const auto& name_index : _name_to_write_desc) {
		bindings.emplace_back(name_index.second, &name_index.first);
	}
	std::sort(bindings.begin(), bindings.end());

	std::string key;
	auto append = [&key](uint64_t v) { key += std::to_string(v); key += ','; };
	for (const auto& [index, name] : bindings) {
		append(static_cast<uint64_t>(index));
		const auto buffer_infos = _descriptor_buffer_infos.find(*name);
		if (buffer_infos != _descriptor_buffer_infos.end()) {
			for (const VkDescriptorBufferInfo& info : buffer_infos->second) {
				append(reinterpret_cast<uint64_t>(info.buffer));
				append(info.offset);
				append(info.range);
			}
		}
		const auto image_infos = _descriptor_image_infos.find(*name);
		if (image_infos != _descriptor_image_infos.end()) {
			for (const VkDescriptorImageInfo& info : image_infos->second) {
				append(reinterpret_cast<uint64_t>(info.sampler));
				append(reinterpret_cast<uint64_t>(info.imageView));
				append(static_cast<uint64_t>(info.imageLayout));
			}
		}
		key += ';';
	}
	return key;
}

VkWriteDescriptorSet& Pipeline::setWriteDescriptorSet(
	const std::string& name
) {
	//VkDescriptorSetLayoutBinding infos = _shader->getDescLayoutBindings().at(name);
	//VkWriteDescriptorSet write{};
	//write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
	//write.pNext = nullptr;
	////write.dstSet = _descriptor_sets[0];
	//write.dstBinding = infos.binding;
	//write.dstArrayElement = 0;
	//write.descriptorCount = infos.descriptorCount;
	//write.descriptorType = infos.descriptorType;
	//_write_descriptor_sets.push_back(write);

	//_is_changed = true;

	//return _write_descriptor_sets.back();
	int32_t index = _name_to_write_desc[name];
	return _write_descriptor_sets[index];
}

void Pipeline::setSamplers(
	const std::string& name,
	const std::vector<Sampler*>& samp
) {
	VkWriteDescriptorSet& write = setWriteDescriptorSet(name);
	std::vector<VkDescriptorImageInfo>& descriptor_image_infos = _descriptor_image_infos[name];
	int32_t i = 0;
	descriptor_image_infos.resize(samp.size());
	for (const Sampler* s : samp) {
		VkDescriptorImageInfo& desc_img_info = descriptor_image_infos[i++];
		desc_img_info.sampler = s->vkObj();
		desc_img_info.imageView = nullptr;
		desc_img_info.imageLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	}

	write.pBufferInfo = nullptr;
	write.pImageInfo = _descriptor_image_infos[name].data();
	write.pTexelBufferView = nullptr;
}

void Pipeline::setSamplers(
	const std::string& name,
	std::initializer_list<Sampler*> samp
) {
	VkWriteDescriptorSet& write = setWriteDescriptorSet(name);
	std::vector<VkDescriptorImageInfo>& descriptor_image_infos = _descriptor_image_infos[name];
	int32_t i = 0;
	descriptor_image_infos.resize(samp.size());
	for (const Sampler* s : samp) {
		VkDescriptorImageInfo& desc_img_info = descriptor_image_infos[i++];
		desc_img_info.sampler = s->vkObj();
		desc_img_info.imageView = nullptr;
		desc_img_info.imageLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	}

	write.pBufferInfo = nullptr;
	write.pImageInfo = _descriptor_image_infos[name].data();
	write.pTexelBufferView = nullptr;
}

void Pipeline::setTextures2D(
	const std::string& name,
	const std::vector<Texture2D*>& textures
) {
	VkWriteDescriptorSet& write = setWriteDescriptorSet(name);
	std::vector<VkDescriptorImageInfo>& descriptor_image_infos = _descriptor_image_infos[name];
	int32_t i = 0;
	descriptor_image_infos.resize(textures.size());
	for (const Texture2D* t : textures) {
		VkDescriptorImageInfo& desc_img_info = descriptor_image_infos[i++];
		desc_img_info.sampler = t->getSampler();
		desc_img_info.imageView = t->getImageView();
		desc_img_info.imageLayout = t->getImageLayout();
	}

	write.pBufferInfo = nullptr;
	write.pImageInfo = descriptor_image_infos.data();
	write.pTexelBufferView = nullptr;
}

void Pipeline::setTextures2D(
	const std::string& name,
	std::initializer_list<Texture2D*> textures
) {
	VkWriteDescriptorSet& write = setWriteDescriptorSet(name);
	std::vector<VkDescriptorImageInfo>& descriptor_image_infos = _descriptor_image_infos[name];
	int32_t i = 0;
	descriptor_image_infos.resize(textures.size());
	for (const Texture2D* t : textures) {
		VkDescriptorImageInfo& desc_img_info = descriptor_image_infos[i++];
		desc_img_info.sampler = t->getSampler();
		desc_img_info.imageView = t->getImageView();
		desc_img_info.imageLayout = t->getImageLayout();
	}

	write.pBufferInfo = nullptr;
	write.pImageInfo = descriptor_image_infos.data();
	write.pTexelBufferView = nullptr;
}

void Pipeline::setImages2D(
	const std::string& name,
	const std::vector<Image2D*>& images
) {
	VkWriteDescriptorSet& write = setWriteDescriptorSet(name);
	std::vector<VkDescriptorImageInfo>& descriptor_image_infos = _descriptor_image_infos[name];
	int32_t i = 0;
	descriptor_image_infos.resize(images.size());
	for (const Image2D* img : images) {
		VkDescriptorImageInfo& desc_img_info = descriptor_image_infos[i++];
		desc_img_info.sampler = nullptr;
		desc_img_info.imageView = img->getImageView();
		desc_img_info.imageLayout = img->getImageLayout();
	}

	write.pBufferInfo = nullptr;
	write.pImageInfo = descriptor_image_infos.data();
	write.pTexelBufferView = nullptr;
}

void Pipeline::setImages2D(
	const std::string& name,
	std::initializer_list<Image2D*> images
) {
	VkWriteDescriptorSet& write = setWriteDescriptorSet(name);
	std::vector<VkDescriptorImageInfo>& descriptor_image_infos = _descriptor_image_infos[name];
	int32_t i = 0;
	descriptor_image_infos.resize(images.size());
	for (const Image2D* img : images) {
		VkDescriptorImageInfo& desc_img_info = descriptor_image_infos[i++];
		desc_img_info.sampler = nullptr;
		desc_img_info.imageView = img->getImageView();
		desc_img_info.imageLayout = img->getImageLayout();
	}

	write.pBufferInfo = nullptr;
	write.pImageInfo = descriptor_image_infos.data();
	write.pTexelBufferView = nullptr;
}

void Pipeline::setDescriptorSetLayoutBinding(std::vector<VkDescriptorSetLayoutBinding>& descriptor_set_binding_arr, const std::unordered_map<std::string, VkDescriptorSetLayoutBinding>& buffer_arr) {
	for (auto& name_buff : buffer_arr) {
		const VkDescriptorSetLayoutBinding& buff_info = name_buff.second;
		descriptor_set_binding_arr.push_back(buff_info);
	}
}

void Pipeline::createDescriptorSetLayout(std::vector<VkDescriptorSetLayoutBinding>& descriptor_set_layout_binding_arr) {
	VkDescriptorSetLayoutCreateInfo descriptor_set_layout_info{};
	descriptor_set_layout_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
	descriptor_set_layout_info.pNext = nullptr;
	descriptor_set_layout_info.flags = 0;
	descriptor_set_layout_info.bindingCount = descriptor_set_layout_binding_arr.size();
	descriptor_set_layout_info.pBindings = descriptor_set_layout_binding_arr.data();

	VkDescriptorSetLayout descriptor_set_layout{};
	_descriptor_set_layout.push_back(descriptor_set_layout);
	VkResult vk_result = vkCreateDescriptorSetLayout(
		_shader->getDevice()->vkObj(),
		&descriptor_set_layout_info,
		nullptr,
		_descriptor_set_layout.data()
	);
	if (vk_result != VK_SUCCESS) {
		throw std::runtime_error("Error: failed creating descriptor set layout:!");
	}
}

void Pipeline::createDescriptorPool() {
	// update() met en cache un descriptor set par état des ressources : le pool doit pouvoir en
	// contenir max_sets, et ses tailles doivent donc couvrir max_sets fois chaque binding
	// (avant : tailles pour un seul set, épuisement du pool toléré seulement par certains pilotes).
	constexpr uint32_t max_sets = 1000;
	std::vector<VkDescriptorPoolSize> descriptor_pool_size_arr;

	for (VkDescriptorSetLayoutBinding& dslb : _descriptor_set_layout_bindings) {
		VkDescriptorPoolSize descriptor_pool_size{};
		descriptor_pool_size.type = dslb.descriptorType;
		descriptor_pool_size.descriptorCount = dslb.descriptorCount * max_sets;
		descriptor_pool_size_arr.push_back(descriptor_pool_size);
	}

	VkDescriptorPoolCreateInfo descriptor_pool_info{};
	descriptor_pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
	descriptor_pool_info.pNext = nullptr;
	descriptor_pool_info.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
	descriptor_pool_info.maxSets = max_sets;
	descriptor_pool_info.poolSizeCount = descriptor_pool_size_arr.size();
	descriptor_pool_info.pPoolSizes = descriptor_pool_size_arr.data();

	VkResult vk_result = vkCreateDescriptorPool(
		_shader->getDevice()->vkObj(),
		&descriptor_pool_info,
		nullptr,
		&_descriptor_pool
	);
	if (vk_result != VK_SUCCESS) {
		throw std::runtime_error("Error: failed creating the descriptor pool!");
	}
}

void Pipeline::allocateDescriptorSet() {
	//_descriptor_sets.resize(_descriptor_set_layout.size());

	VkDescriptorSetAllocateInfo descriptor_sets_info{};
	descriptor_sets_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
	descriptor_sets_info.pNext = nullptr;
	descriptor_sets_info.descriptorPool = _descriptor_pool;
	descriptor_sets_info.descriptorSetCount = _descriptor_set_layout.size();
	descriptor_sets_info.pSetLayouts = _descriptor_set_layout.data();

	// Un VkDescriptorSet par layout (avant : adresse d'une seule variable, débordement s'il y en avait plusieurs).
	std::vector<VkDescriptorSet> dst_sets(_descriptor_set_layout.size(), VK_NULL_HANDLE);

	VkResult vk_result = vkAllocateDescriptorSets(
		_shader->getDevice()->vkObj(),
		&descriptor_sets_info,
		dst_sets.data()
	);
	if (vk_result != VK_SUCCESS) {
		throw std::runtime_error("Error: failed allocating descriptor sets!");
	}

	_descriptor_sets_pool.push_back(dst_sets[0]);
	// _descriptor_sets[0] = _descriptor_sets_pool.back();
}

void Pipeline::update() {
	const std::string key = descriptorStateKey();
	auto cached = _cbk_to_descriptor_set.find(key);
	if (cached == _cbk_to_descriptor_set.end()) {
		allocateDescriptorSet();
		VkDescriptorSet desc_set = _descriptor_sets_pool.back();

		for (VkWriteDescriptorSet& write_desc_set : _write_descriptor_sets) {
			write_desc_set.dstSet = desc_set;
		}

		vkUpdateDescriptorSets(
			_shader->getDevice()->vkObj(),
			_write_descriptor_sets.size(),
			_write_descriptor_sets.data(),
			0,
			nullptr
		);

		cached = _cbk_to_descriptor_set.emplace(key, static_cast<int32_t>(_descriptor_sets_pool.size()) - 1).first;
	}

	_descriptor_sets[0] = _descriptor_sets_pool[cached->second];

	_is_changed = false;
}

void Pipeline::reset() {
	if(!_descriptor_sets_pool.size()){
		return;
	}

	vkFreeDescriptorSets(
		_shader->getDevice()->vkObj(),
		_descriptor_pool,
		_descriptor_sets_pool.size(),
		_descriptor_sets_pool.data()
	);
	_descriptor_sets_pool.clear();

	_cbk_to_descriptor_set.clear();
}

void Pipeline::createDescriptorSetLayout() {
	setDescriptorSetLayoutBinding(
		_descriptor_set_layout_bindings,
		_shader->getDescLayoutBindings()
	);

	if (!_descriptor_set_layout_bindings.size()) {
		return;
	}
	createDescriptorSetLayout(_descriptor_set_layout_bindings);
	//updateDescriptorSets();
}

void Pipeline::destroyDescriptorSet() {
	if (_descriptor_pool == VK_NULL_HANDLE) {
		return;
	}

	reset();
	

	vkDestroyDescriptorPool(
		_shader->getDevice()->vkObj(),
		_descriptor_pool,
		nullptr
	);
	destroyDescriptorSetLayout();
}

void Pipeline::destroyDescriptorSetLayout() {
	for (auto _dsl : _descriptor_set_layout) {
		vkDestroyDescriptorSetLayout(
			_shader->getDevice()->vkObj(),
			_dsl,
			nullptr
		);
	}
}

void Pipeline::createPipelineLayout() {
	VkPipelineLayoutCreateInfo pipeline_layout_info{};
	pipeline_layout_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
	pipeline_layout_info.pNext = nullptr;
	pipeline_layout_info.flags = 0;
	pipeline_layout_info.setLayoutCount = _descriptor_set_layout.size();
	pipeline_layout_info.pSetLayouts = _descriptor_set_layout.data();
	pipeline_layout_info.pushConstantRangeCount = (_shader->getPushConstantRange().size > 0);
	pipeline_layout_info.pPushConstantRanges = &_shader->getPushConstantRange();

	VkResult vk_result = vkCreatePipelineLayout(
		_shader->getDevice()->vkObj(),
		&pipeline_layout_info,
		nullptr,
		&_pipeline_layout
	);
	if (vk_result != VK_SUCCESS) {
		throw std::runtime_error("Error: failed creating the pipeline layout!");
	}
}

void Pipeline::destroyPipelineLayout() {
	if (!_pipeline_layout) {
		return;
	}
	vkDestroyPipelineLayout(
		_shader->getDevice()->vkObj(),
		_pipeline_layout,
		nullptr
	);
}

void Pipeline::destroyPipeline() {
	if (!_pipeline) {
		return;
	}
	vkDestroyPipeline(
		_shader->getDevice()->vkObj(),
		_pipeline,
		nullptr
	);
}