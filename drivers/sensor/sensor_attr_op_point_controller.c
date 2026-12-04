
#include <zephyr/types.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/logging/log.h>
#include <zephyr/pm/op_point.h>

LOG_MODULE_REGISTER(sensor_attr_op_point_controller, CONFIG_SENSOR_LOG_LEVEL);

#define DT_DRV_COMPAT zephyr_sensor_attr_op_point_controller

struct sensor_attr_op_point_config {
    enum sensor_attribute attr;
    struct sensor_value val;
};

static int sensor_attr_op_point_apply(const struct device *dev, struct op_point *op)
{
    const struct sensor_attr_op_point_config *cfg = op->config;

    return sensor_attr_set(dev, 0, cfg->attr, &cfg->val);
}

const struct op_point_controller PM_OP_POINT_CONTROLLER_ID(DT_DRV_INST(0)) = {
    .apply = &sensor_attr_op_point_apply,
};

#define SENSOR_ATTR_OP_POINT_CONFIG(node_id) \
    static const struct sensor_attr_op_point_config _CONCAT(zephyr_sensor_attr_op_point_cfg, node_id) = { \
        .attr = DT_PROP(node_id, attr), \
        .val = { \
            .val1 = DT_PROP(node_id, val1), \
            .val2 = DT_PROP_OR(node_id, val2, 0), \
        }, \
    }; \
    const struct op_point PM_OP_POINT_ID(node_id) = { \
        .config = &_CONCAT(zephyr_sensor_attr_op_point_cfg, node_id), \
    };

DT_INST_FOREACH_CHILD_STATUS_OKAY(0, SENSOR_ATTR_OP_POINT_CONFIG)